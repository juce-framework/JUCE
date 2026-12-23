/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-8-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

#if JUCE_MAC
using Base = NSViewComponent;
#else
using Base = UIViewComponent;
#endif

struct VideoComponent::Pimpl   : public Base
{
    Pimpl (VideoComponent& ownerToUse, bool useNativeControlsIfAvailable)
        : owner (ownerToUse),
          playerController (*this, useNativeControlsIfAvailable)
    {
        setVisible (true);

        // Without native controls on macOS there's no view, and paint() draws the frames.
        if (auto* view = playerController.getView())
        {
            setView (view);

           #if JUCE_MAC
            [view setNextResponder: [view superview]];
            [view setWantsLayer: YES];
           #endif
        }
        else
        {
            setInterceptsMouseClicks (false, false);
        }
    }

    ~Pimpl() override
    {
        close();
        setView (nil);
    }

    Result load (const File& file)
    {
        auto r = load (createNSURLFromFile (file));

        if (r.wasOk())
            currentFile = file;

        return r;
    }

    Result load (const URL& url)
    {
        auto r = load ([NSURL URLWithString: juceStringToNS (url.toString (true))]);

        if (r.wasOk())
            currentURL = url;

        return r;
    }

    Result load (NSURL* url)
    {
        if (url != nil)
        {
            close();
            return playerController.load (url);
        }

        return Result::fail ("Couldn't open movie");
    }

    void loadAsync (const URL& url, std::function<void (const URL&, Result)> callback)
    {
        if (url.isEmpty())
        {
            jassertfalse;
            return;
        }

        currentURL = url;
        stoppedAtEnd = false;
        ended = false;

        jassert (callback != nullptr);

        loadFinishedCallback = std::move (callback);

        playerController.loadAsync (url);
    }

    void close()
    {
        stop();
        playerController.close();
        currentFile = File();
        currentURL = {};
        stoppedAtEnd = false;
        ended = false;

       #if JUCE_MAC
        frame = {};
        setOpaque (false);
        repaint();
       #endif
    }

    bool isOpen() const noexcept        { return playerController.getPlayer() != nil; }
    bool isPlaying() const noexcept     { return ! approximatelyEqual (getSpeed(), 0.0); }

    void play() noexcept
    {
        // The player stays at the end after it stopped there, so we go back to the start, as on the other platforms.
        if (stoppedAtEnd)
            setPosition (0.0);

        ended = false;
        [playerController.getPlayer() play];
        setSpeed (playSpeedMult);
    }

    void stop() noexcept                { [playerController.getPlayer() pause]; }

    void setEndAction (VideoComponent::EndAction newEndAction)
    {
        endAction = newEndAction;
        playerController.setLoopAtEnd (endAction == VideoComponent::EndAction::loop);
    }

    VideoComponent::EndAction getEndAction() const  { return endAction; }

    void setPosition (double newPosition)
    {
        const auto wasEnded = std::exchange (ended, false);
        stoppedAtEnd = false;

        if (auto* p = playerController.getPlayer())
        {
            const auto seekId = ++lastSeekId;
            CMTime t = { (CMTimeValue) (100000.0 * newPosition),
                         (CMTimeScale) 100000, kCMTimeFlags_Valid, {} };

            if ([[p currentItem] status] == AVPlayerItemStatusReadyToPlay)
            {
                seekTarget = newPosition;

                const SafePointer<Pimpl> safeThis (this);

                [p seekToTime: t
              toleranceBefore: kCMTimeZero
               toleranceAfter: kCMTimeZero
            completionHandler: ^(BOOL)
                               {
                                   MessageManager::callAsync ([safeThis, seekId]
                                                              {
                                                                  if (safeThis != nullptr && safeThis->lastSeekId == seekId)
                                                                      safeThis->seekTarget.reset();
                                                              });
                               }];
            }
            else
            {
                seekTarget.reset();

                [p seekToTime: t
              toleranceBefore: kCMTimeZero
               toleranceAfter: kCMTimeZero];
            }
        }

        // A seek to the end ends a stopped video, so the next `play()` starts from 0.
        const auto duration = getDuration();

        if (! isPlaying() && endAction != VideoComponent::EndAction::loop && duration > 0.0 && newPosition >= duration)
        {
            applyEnd();

            // A video that already ended doesn't report the end again.
            if (wasEnded)
                return;

            // Post `onEndReached`, as playback does, so it doesn't run inside `setPlayPosition()`.
            // Call a copy of `onEndReached`, because it may delete the `VideoComponent`.
            MessageManager::callAsync ([safeThis = SafePointer<Pimpl> (this)]
                                       {
                                           if (safeThis == nullptr)
                                               return;

                                           const auto callback = safeThis->owner.onEndReached;
                                           NullCheckedInvocation::invoke (callback);
                                       });
        }
    }

    double getPosition() const
    {
        auto* p = playerController.getPlayer();

        if (p == nil)
            return 0.0;

        const auto position = seekTarget.value_or (toSeconds ([p currentTime]));
        const auto duration = getDuration();
        return duration > 0.0 ? jmin (position, duration) : position;
    }

    void setSpeed (double newSpeed)
    {
        playSpeedMult = newSpeed;

        // Calling non 0.0 speed on a paused player would start it...
        if (isPlaying())
            [playerController.getPlayer() setRate: (float) playSpeedMult];
    }

    double getSpeed() const
    {
        if (auto* p = playerController.getPlayer())
            return [p rate];

        return 0.0;
    }

    Rectangle<int> getNativeSize() const
    {
        if (auto* p = playerController.getPlayer())
        {
            auto s = [[p currentItem] presentationSize];
            return { (int) s.width, (int) s.height };
        }

        return {};
    }

    double getDuration() const
    {
        if (auto* p = playerController.getPlayer())
            return toSeconds ([[p currentItem] duration]);

        return 0.0;
    }

    void setVolume (float newVolume)
    {
        [playerController.getPlayer() setVolume: newVolume];
    }

    float getVolume() const
    {
        if (auto* p = playerController.getPlayer())
            return [p volume];

        return 0.0f;
    }

    // On macOS the identifier is a Core Audio device UID. iOS can't select the device, so there we only store it.
    void setAudioOutputDevice (const String& deviceID)
    {
        audioOutputDeviceID = deviceID;

       #if JUCE_MAC
        playerController.setAudioOutputDevice (deviceID);
       #endif
    }

    String getAudioOutputDevice() const                 { return audioOutputDeviceID; }

   #if JUCE_MAC
    void paint (Graphics& g) override
    {
        if (! frame.isValid())
            return;

        g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
        g.drawImage (frame, getLocalBounds().toFloat());
    }
   #endif

    File currentFile;
    URL currentURL;

private:
    //==============================================================================
    template <typename Derived>
    class PlayerControllerBase
    {
    public:
        void setLoopAtEnd (bool shouldLoop)
        {
            loopAtEnd = shouldLoop;
            applyActionAtItemEnd();
        }

        ~PlayerControllerBase()
        {
            // Derived classes must call detachPlayerStatusObserver() before destruction!
            jassert (! playerStatusObserverAttached);

            // Derived classes must call detachPlaybackObserver() before destruction!
            jassert (! playbackObserverAttached);

            // Note that it's unsafe to call detachPlayerStatusObserver and detachPlaybackObserver
            // directly here, because those functions call into the derived class, which will have
            // been destroyed at this point.
        }

    protected:
        //==============================================================================
        struct JucePlayerStatusObserverClass : public ObjCClass<NSObject>
        {
            JucePlayerStatusObserverClass()    : ObjCClass<NSObject> ("JucePlayerStatusObserverClass_")
            {
                JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wundeclared-selector")
                addMethod (@selector (observeValueForKeyPath:ofObject:change:context:), valueChanged);
                JUCE_END_IGNORE_WARNINGS_GCC_LIKE

                addIvar<PlayerAsyncInitialiser*> ("owner");

                registerClass();
            }

            //==============================================================================
            static PlayerControllerBase& getOwner (id self) { return *getIvar<PlayerControllerBase*> (self, "owner"); }
            static void setOwner (id self, PlayerControllerBase* p) { object_setInstanceVariable (self, "owner", p); }

        private:
            static void valueChanged (id self, SEL, NSString* keyPath, id,
                                      NSDictionary<NSString*, id>* change, void*)
            {
                auto& owner = getOwner (self);

                if ([keyPath isEqualToString: nsStringLiteral ("rate")])
                {
                    auto oldRate = [[change objectForKey: NSKeyValueChangeOldKey] floatValue];
                    auto newRate = [[change objectForKey: NSKeyValueChangeNewKey] floatValue];

                    if (approximatelyEqual (oldRate, 0.0f) && ! approximatelyEqual (newRate, 0.0f))
                        owner.playbackStarted();
                    else if (! approximatelyEqual (oldRate, 0.0f) && approximatelyEqual (newRate, 0.0f))
                        owner.playbackStopped();
                }
                else if ([keyPath isEqualToString: nsStringLiteral ("status")])
                {
                    auto status = [[change objectForKey: NSKeyValueChangeNewKey] intValue];

                    if (status == AVPlayerStatusFailed)
                        owner.errorOccurred();
                }
            }
        };

        //==============================================================================
        struct JucePlayerItemPlaybackStatusObserverClass : public ObjCClass<NSObject>
        {
            JucePlayerItemPlaybackStatusObserverClass()    : ObjCClass<NSObject> ("JucePlayerItemPlaybackStatusObserverClass_")
            {
                JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wundeclared-selector")
                addMethod (@selector (processNotification:), notificationReceived);
                JUCE_END_IGNORE_WARNINGS_GCC_LIKE

                addIvar<PlayerControllerBase*> ("owner");

                registerClass();
            }

            //==============================================================================
            static PlayerControllerBase& getOwner (id self) { return *getIvar<PlayerControllerBase*> (self, "owner"); }
            static void setOwner (id self, PlayerControllerBase* p) { object_setInstanceVariable (self, "owner", p); }

        private:
            static void notificationReceived (id self, SEL, NSNotification* notification)
            {
                if ([notification.name isEqualToString: AVPlayerItemDidPlayToEndTimeNotification])
                    getOwner (self).playbackReachedEndTime ((AVPlayerItem*) notification.object);
            }
        };

        //==============================================================================
        class PlayerAsyncInitialiser
        {
        public:
            PlayerAsyncInitialiser (PlayerControllerBase& ownerToUse)
                : owner (ownerToUse),
                  assetKeys ([[NSArray alloc] initWithObjects: nsStringLiteral ("duration"), nsStringLiteral ("tracks"),
                                                               nsStringLiteral ("playable"), nil])
            {
                static JucePlayerItemPreparationStatusObserverClass cls;
                playerItemPreparationStatusObserver.reset ([cls.createInstance() init]);
                JucePlayerItemPreparationStatusObserverClass::setOwner (playerItemPreparationStatusObserver.get(), this);
            }

            ~PlayerAsyncInitialiser()
            {
                detachPreparationStatusObserver();
            }

            void loadAsync (URL url)
            {
                auto nsUrl = [NSURL URLWithString: juceStringToNS (url.toString (true))];
                JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wnullable-to-nonnull-conversion")
                asset.reset ([[AVURLAsset alloc] initWithURL: nsUrl options: nil]);
                JUCE_END_IGNORE_WARNINGS_GCC_LIKE

                const auto generation = ++loadGeneration;
                const WeakReference<PlayerAsyncInitialiser> safeThis { this };
                [asset.get() loadValuesAsynchronouslyForKeys: assetKeys.get()
                                           completionHandler: ^()
                {
                    if (! MessageManager::callAsync ([safeThis, generation, url]
                    {
                        if (safeThis != nullptr && safeThis->loadGeneration == generation)
                            safeThis->checkAllKeysReadyFor (safeThis->asset.get(), url);
                    }))
                        Logger::writeToLog ("Failed to schedule video asset preparation");
                }];
            }

        private:
            //==============================================================================
            struct JucePlayerItemPreparationStatusObserverClass : public ObjCClass<NSObject>
            {
                JucePlayerItemPreparationStatusObserverClass()    : ObjCClass<NSObject> ("JucePlayerItemStatusObserverClass_")
                {
                    JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wundeclared-selector")
                    addMethod (@selector (observeValueForKeyPath:ofObject:change:context:), valueChanged);
                    JUCE_END_IGNORE_WARNINGS_GCC_LIKE

                    addIvar<PlayerAsyncInitialiser*> ("owner");

                    registerClass();
                }

                //==============================================================================
                static PlayerAsyncInitialiser& getOwner (id self) { return *getIvar<PlayerAsyncInitialiser*> (self, "owner"); }
                static void setOwner (id self, PlayerAsyncInitialiser* p) { object_setInstanceVariable (self, "owner", p); }

            private:
                static void valueChanged (id self, SEL, NSString*, id object,
                                          NSDictionary<NSString*, id>* change, void* context)
                {
                    auto& owner = getOwner (self);

                    if (context == &owner)
                    {
                        auto* playerItem = (AVPlayerItem*) object;
                        auto* urlAsset = (AVURLAsset*) playerItem.asset;

                        URL url (nsStringToJuce (urlAsset.URL.absoluteString));
                        auto oldStatus = [[change objectForKey: NSKeyValueChangeOldKey] intValue];
                        auto newStatus = [[change objectForKey: NSKeyValueChangeNewKey] intValue];

                        // Ignore spurious notifications
                        if (oldStatus == newStatus)
                            return;

                        if (newStatus == AVPlayerItemStatusFailed)
                        {
                            auto errorMessage = playerItem.error != nil
                                              ? nsStringToJuce (playerItem.error.localizedDescription)
                                              : String();

                            owner.notifyOwnerPreparationFinished (url, Result::fail (errorMessage), nullptr);
                        }
                        else if (newStatus == AVPlayerItemStatusReadyToPlay)
                        {
                            owner.notifyOwnerPreparationFinished (url, Result::ok(), owner.player.get());
                        }
                        else
                        {
                            jassertfalse;
                        }
                    }
                }
            };

            //==============================================================================
            PlayerControllerBase& owner;

            std::unique_ptr<AVURLAsset, NSObjectDeleter> asset;
            std::unique_ptr<NSArray<NSString*>, NSObjectDeleter> assetKeys;
            std::unique_ptr<AVPlayerItem, NSObjectDeleter> playerItem;
            std::unique_ptr<NSObject, NSObjectDeleter> playerItemPreparationStatusObserver;
            std::unique_ptr<AVPlayer, NSObjectDeleter> player;
            uint64 loadGeneration = 0;

            //==============================================================================
            void checkAllKeysReadyFor (AVAsset* assetToCheck, const URL& url)
            {
                NSError* error = nil;

                [[maybe_unused]] int successCount = 0;

                for (NSString* key : assetKeys.get())
                {
                    switch ([assetToCheck statusOfValueForKey: key error: &error])
                    {
                        case AVKeyValueStatusLoaded:
                        {
                            ++successCount;
                            break;
                        }
                        case AVKeyValueStatusCancelled:
                        {
                            notifyOwnerPreparationFinished (url, Result::fail ("Loading cancelled"), nullptr);
                            return;
                        }
                        case AVKeyValueStatusFailed:
                        {
                            auto errorMessage = error != nil ? nsStringToJuce (error.localizedDescription) : String();
                            notifyOwnerPreparationFinished (url, Result::fail (errorMessage), nullptr);
                            return;
                        }

                        case AVKeyValueStatusUnknown:
                        case AVKeyValueStatusLoading:
                        default:
                            break;
                    }
                }

                jassert (successCount == (int) [assetKeys.get() count]);
                preparePlayerItem();
            }

            void preparePlayerItem()
            {
                playerItem.reset ([[AVPlayerItem alloc] initWithAsset: asset.get()]);

                attachPreparationStatusObserver();

                player.reset ([[AVPlayer alloc] initWithPlayerItem: playerItem.get()]);
            }

            //==============================================================================
            void attachPreparationStatusObserver()
            {
                [playerItem.get() addObserver: playerItemPreparationStatusObserver.get()
                                   forKeyPath: nsStringLiteral ("status")
                                      options: NSKeyValueObservingOptionOld | NSKeyValueObservingOptionNew
                                      context: this];
            }

            void detachPreparationStatusObserver()
            {
                if (playerItem != nullptr && playerItemPreparationStatusObserver != nullptr)
                {
                    [playerItem.get() removeObserver: playerItemPreparationStatusObserver.get()
                                          forKeyPath: nsStringLiteral ("status")
                                             context: this];
                }
            }

            //==============================================================================
            void notifyOwnerPreparationFinished (const URL& url, Result r, AVPlayer* preparedPlayer)
            {
                MessageManager::callAsync ([url, preparedPlayer, r,
                                            safeThis = WeakReference<PlayerAsyncInitialiser> { this }]() mutable
                {
                    if (safeThis != nullptr)
                        safeThis->owner.playerPreparationFinished (url, r, preparedPlayer);
                });
            }

            JUCE_DECLARE_WEAK_REFERENCEABLE (PlayerAsyncInitialiser)
        };

        //==============================================================================
        Pimpl& owner;
        bool useNativeControls;

        PlayerAsyncInitialiser playerAsyncInitialiser;
        std::unique_ptr<NSObject, NSObjectDeleter> playerStatusObserver;
        std::unique_ptr<NSObject, NSObjectDeleter> playerItemPlaybackStatusObserver;

        //==============================================================================
        PlayerControllerBase (Pimpl& ownerToUse, bool useNativeControlsIfAvailable)
            : owner (ownerToUse),
              useNativeControls (useNativeControlsIfAvailable),
              playerAsyncInitialiser (*this)
        {
            static JucePlayerStatusObserverClass playerObserverClass;
            playerStatusObserver.reset ([playerObserverClass.createInstance() init]);
            JucePlayerStatusObserverClass::setOwner (playerStatusObserver.get(), this);

            static JucePlayerItemPlaybackStatusObserverClass itemObserverClass;
            playerItemPlaybackStatusObserver.reset ([itemObserverClass.createInstance() init]);
            JucePlayerItemPlaybackStatusObserverClass::setOwner (playerItemPlaybackStatusObserver.get(), this);
        }

        //==============================================================================
        void attachPlayerStatusObserver()
        {
            [crtp().getPlayer() addObserver: playerStatusObserver.get()
                                 forKeyPath: nsStringLiteral ("rate")
                                    options: NSKeyValueObservingOptionOld | NSKeyValueObservingOptionNew
                                    context: this];

            [crtp().getPlayer() addObserver: playerStatusObserver.get()
                                 forKeyPath: nsStringLiteral ("status")
                                    options: NSKeyValueObservingOptionNew
                                    context: this];

            playerStatusObserverAttached = true;
        }

        void detachPlayerStatusObserver()
        {
            if (crtp().getPlayer() != nullptr && playerStatusObserver != nullptr)
            {
                [crtp().getPlayer() removeObserver: playerStatusObserver.get()
                                        forKeyPath: nsStringLiteral ("rate")
                                           context: this];

                [crtp().getPlayer() removeObserver: playerStatusObserver.get()
                                        forKeyPath: nsStringLiteral ("status")
                                           context: this];
            }

            playerStatusObserverAttached = false;
        }

        void attachPlaybackObserver()
        {
            JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wundeclared-selector")
            [[NSNotificationCenter defaultCenter] addObserver: playerItemPlaybackStatusObserver.get()
                                                     selector: @selector (processNotification:)
                                                         name: AVPlayerItemDidPlayToEndTimeNotification
                                                       object: [crtp().getPlayer() currentItem]];
            JUCE_END_IGNORE_WARNINGS_GCC_LIKE

            playbackObserverAttached = true;
        }

        void detachPlaybackObserver()
        {
            JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wundeclared-selector")
            [[NSNotificationCenter defaultCenter] removeObserver: playerItemPlaybackStatusObserver.get()];
            JUCE_END_IGNORE_WARNINGS_GCC_LIKE

            playbackObserverAttached = false;
        }

        // A looping player keeps playing at the end, so that playbackReachedEndTime() can go back to the start without
        // stopping in between.
        void applyActionAtItemEnd()
        {
            [crtp().getPlayer() setActionAtItemEnd: loopAtEnd ? AVPlayerActionAtItemEndNone : AVPlayerActionAtItemEndPause];
        }

    private:
        //==============================================================================
        Derived& crtp() { return static_cast<Derived&> (*this); }

        //==============================================================================
        void playerPreparationFinished (const URL& url, Result r, AVPlayer* preparedPlayer)
        {
            if (preparedPlayer != nil)
                crtp().setPlayer (preparedPlayer);

            owner.playerPreparationFinished (url, r);
        }

        // Called on the thread that posted the notification. When looping, we seek the item right here, because a trip
        // through the message thread would hold the last frame for longer.
        void playbackReachedEndTime (AVPlayerItem* item)
        {
            if (loopAtEnd)
            {
                [item seekToTime: kCMTimeZero toleranceBefore: kCMTimeZero toleranceAfter: kCMTimeZero completionHandler: nil];
                return;
            }

            MessageManager::callAsync ([safeThis = WeakReference<PlayerControllerBase> { this }]() mutable
                                       {
                                           if (safeThis != nullptr)
                                               safeThis->owner.playbackReachedEndTime();
                                       });
        }

        //==============================================================================
        void errorOccurred()
        {
            auto errorMessage = (crtp().getPlayer() != nil && crtp().getPlayer().error != nil)
                              ? nsStringToJuce (crtp().getPlayer().error.localizedDescription)
                              : String();

            owner.errorOccurred (errorMessage);
        }

        void playbackStarted()
        {
            owner.playbackStarted();
        }

        void playbackStopped()
        {
            owner.playbackStopped();
        }

        bool playerStatusObserverAttached = false, playbackObserverAttached = false;
        std::atomic<bool> loopAtEnd { false };

        JUCE_DECLARE_WEAK_REFERENCEABLE (PlayerControllerBase)
    };

   #if JUCE_MAC
    //==============================================================================
    class PlayerController  : public PlayerControllerBase<PlayerController>
    {
    public:
        PlayerController (Pimpl& ownerToUse, bool useNativeControlsIfAvailable)
            : PlayerControllerBase (ownerToUse, useNativeControlsIfAvailable)
        {
            wrappedPlayer = [&]() -> std::unique_ptr<WrappedPlayer>
            {
                if (useNativeControls)
                    return std::make_unique<WrappedPlayerView>();

                return std::make_unique<WrappedPlayerFrames>();
            }();
        }

        // Returns nil when the frames come from getVideoOutput().
        NSView* getView()
        {
            return wrappedPlayer->getView();
        }

        // Returns nil without a player or when the frames are shown by getView().
        AVPlayerItemVideoOutput* getVideoOutput() const
        {
            return wrappedPlayer->getVideoOutput();
        }

        Result load (NSURL* url)
        {
            if (auto player = [AVPlayer playerWithURL: url])
            {
                setPlayer (player);
                return Result::ok();
            }

            return Result::fail ("Couldn't open movie");
        }

        void loadAsync (URL url)
        {
            playerAsyncInitialiser.loadAsync (url);
        }

        void close() { setPlayer (nil); }

        void setPlayer (AVPlayer* player)
        {
            detachPlayerStatusObserver();
            detachPlaybackObserver();
            owner.seekTarget.reset();

            wrappedPlayer->setPlayer (player);
            applyActionAtItemEnd();
            applyAudioOutputDevice();

            if (player != nil)
            {
                attachPlayerStatusObserver();
                attachPlaybackObserver();
            }
        }

        AVPlayer* getPlayer() const
        {
            return wrappedPlayer->getPlayer();
        }

        // An empty UID means the system's default output device. A playing video switches devices without a reopen.
        void setAudioOutputDevice (const String& deviceUid)
        {
            audioOutputDeviceUid = deviceUid;
            applyAudioOutputDevice();
        }

    private:
        void applyAudioOutputDevice()
        {
            [getPlayer() setAudioOutputDeviceUniqueID: audioOutputDeviceUid.isEmpty() ? nil : juceStringToNS (audioOutputDeviceUid)];
        }

        String audioOutputDeviceUid;

        struct WrappedPlayer
        {
            virtual ~WrappedPlayer() = default;
            virtual NSView* getView() const = 0;
            virtual AVPlayer* getPlayer() const = 0;
            virtual void setPlayer (AVPlayer*) = 0;
            virtual AVPlayerItemVideoOutput* getVideoOutput() const { return nil; }
        };

        // Hands the frames to the Pimpl, which draws them in paint(). A view would always be drawn over the window's
        // components, so other components couldn't cover, clip or blend the video.
        class WrappedPlayerFrames : public WrappedPlayer
        {
        public:
            NSView* getView() const override                            { return nil; }
            AVPlayer* getPlayer() const override                        { return player.get(); }
            AVPlayerItemVideoOutput* getVideoOutput() const override    { return output.get(); }

            void setPlayer (AVPlayer* newPlayer) override
            {
                if (output != nullptr)
                    [[player.get() currentItem] removeOutput: output.get()];

                output = nullptr;
                player.reset ([newPlayer retain]);

                if (auto* item = [newPlayer currentItem])
                {
                    NSDictionary* attributes = @{ (NSString*) kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_32BGRA) };
                    output.reset ([[AVPlayerItemVideoOutput alloc] initWithPixelBufferAttributes: attributes]);
                    [item addOutput: output.get()];
                }
            }

        private:
            NSUniquePtr<AVPlayer> player;
            NSUniquePtr<AVPlayerItemVideoOutput> output;
        };

        class WrappedPlayerView : public WrappedPlayer
        {
        public:
            WrappedPlayerView() = default;
            NSView* getView() const override            { return playerView.get(); }
            AVPlayer* getPlayer() const override        { return [playerView.get() player]; }
            void setPlayer (AVPlayer* player) override  { [playerView.get() setPlayer: player]; }

        private:
            NSUniquePtr<AVPlayerView> playerView        { [[AVPlayerView alloc] init] };
        };

        std::unique_ptr<WrappedPlayer> wrappedPlayer;
    };
   #else
    //==============================================================================
    class PlayerController  : public PlayerControllerBase<PlayerController>
    {
    public:
        PlayerController (Pimpl& ownerToUse, bool useNativeControlsIfAvailable)
            : PlayerControllerBase (ownerToUse, useNativeControlsIfAvailable)
        {
            if (useNativeControls)
            {
                playerViewController.reset ([[AVPlayerViewController alloc] init]);
            }
            else
            {
                static JuceVideoViewerClass cls;
                playerView.reset ([cls.createInstance() init]);

                playerLayer.reset ([[AVPlayerLayer alloc] init]);
                [playerView.get().layer addSublayer: playerLayer.get()];
            }
        }

        UIView* getView()
        {
            if (useNativeControls)
                return [playerViewController.get() view];

            // Should call getView() only once.
            jassert (playerView != nil);
            return playerView.release();
        }

        Result load (NSURL*)
        {
            jassertfalse;
            return Result::fail ("Synchronous loading is not supported on iOS, use loadAsync()");
        }

        void loadAsync (URL url)
        {
            playerAsyncInitialiser.loadAsync (url);
        }

        void close() { setPlayer (nil); }

        AVPlayer* getPlayer() const
        {
            if (useNativeControls)
                return [playerViewController.get() player];

            return [playerLayer.get() player];
        }

        void setPlayer (AVPlayer* playerToUse)
        {
            detachPlayerStatusObserver();
            detachPlaybackObserver();
            owner.seekTarget.reset();

            if (useNativeControls)
                [playerViewController.get() setPlayer: playerToUse];
            else
                [playerLayer.get() setPlayer: playerToUse];

            applyActionAtItemEnd();

            if (playerToUse != nil)
            {
                attachPlayerStatusObserver();
                attachPlaybackObserver();
            }
        }

    private:
        //==============================================================================
        struct JuceVideoViewerClass    : public ObjCClass<UIView>
        {
            JuceVideoViewerClass()  : ObjCClass<UIView> ("JuceVideoViewerClass_")
            {
                addMethod (@selector (layoutSubviews), layoutSubviews);

                registerClass();
            }

        private:
            static void layoutSubviews (id self, SEL)
            {
                sendSuperclassMessage<void> (self, @selector (layoutSubviews));

                UIView* asUIView = (UIView*) self;

                if (auto* previewLayer = getPreviewLayer (self))
                    previewLayer.frame = asUIView.bounds;
            }

            static AVPlayerLayer* getPreviewLayer (id self)
            {
                UIView* asUIView = (UIView*) self;

                if (asUIView.layer.sublayers != nil && [asUIView.layer.sublayers count] > 0)
                    if ([asUIView.layer.sublayers[0] isKindOfClass: [AVPlayerLayer class]])
                        return (AVPlayerLayer*) asUIView.layer.sublayers[0];

                return nil;
            }
        };

        //==============================================================================
        std::unique_ptr<AVPlayerViewController, NSObjectDeleter> playerViewController;

        std::unique_ptr<UIView, NSObjectDeleter> playerView;
        std::unique_ptr<AVPlayerLayer, NSObjectDeleter> playerLayer;
    };
   #endif

    //==============================================================================
    VideoComponent& owner;

    PlayerController playerController;

    std::function<void (const URL&, Result)> loadFinishedCallback;

    double playSpeedMult = 1.0;

    static double toSeconds (const CMTime& t) noexcept
    {
        return t.timescale != 0 ? ((double) t.value / (double) t.timescale) : 0.0;
    }

    void playerPreparationFinished (const URL& url, Result r)
    {
        owner.resized();

        loadFinishedCallback (url, r);
        loadFinishedCallback = nullptr;
    }

    void errorOccurred (const String& errorMessage)
    {
        NullCheckedInvocation::invoke (owner.onErrorOccurred, errorMessage);
    }

    void playbackStarted()
    {
        NullCheckedInvocation::invoke (owner.onPlaybackStarted);
    }

    void playbackStopped()
    {
        NullCheckedInvocation::invoke (owner.onPlaybackStopped);
    }

    void playbackReachedEndTime()
    {
        // The player stopped at the end, because loop was switched on after the end was posted.
        if (endAction == VideoComponent::EndAction::loop)
        {
            setPosition (0.0);
            play();
            return;
        }

        applyEnd();
        NullCheckedInvocation::invoke (owner.onEndReached);
    }

    // The end of the file stops the video until the next `play()`.
    void applyEnd()
    {
        stop();

        if (endAction == VideoComponent::EndAction::rewindToStart)
            setPosition (0.0);
        else
            stoppedAtEnd = true;

        ended = true;
    }

   #if JUCE_MAC
    // Copies the output's frame for the next vblank into frame, if the output has a new one.
    void updateFrame()
    {
        auto* output = playerController.getVideoOutput();

        if (output == nil || ! isShowing())
            return;

        const auto itemTime = [output itemTimeForHostTime: CACurrentMediaTime()];

        if (! [output hasNewPixelBufferForItemTime: itemTime])
            return;

        const CFUniquePtr<CVPixelBufferRef> buffer { [output copyPixelBufferForItemTime: itemTime itemTimeForDisplay: nullptr] };

        if (buffer == nullptr || CVPixelBufferLockBaseAddress (buffer.get(), kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess)
            return;

        const ScopeGuard unlock { [&] { CVPixelBufferUnlockBaseAddress (buffer.get(), kCVPixelBufferLock_ReadOnly); } };

        const auto width = (int) CVPixelBufferGetWidth (buffer.get());
        const auto height = (int) CVPixelBufferGetHeight (buffer.get());
        const auto bytesPerRow = CVPixelBufferGetBytesPerRow (buffer.get());

        if (width <= 0 || height <= 0)
            return;

        if (frame.getWidth() != width || frame.getHeight() != height)
            frame = Image (Image::ARGB, width, height, false, NativeImageType());

        {
            // The buffer's opaque BGRA has the memory layout of the image's ARGB. We copy the rows without converting
            // the video's colour space to sRGB, because the conversion doubles the CPU time for a change of a few
            // levels at most in the videos we tried.
            const Image::BitmapData pixels (frame, Image::BitmapData::writeOnly);
            const auto* source = static_cast<const uint8*> (CVPixelBufferGetBaseAddress (buffer.get()));
            const auto rowBytes = (size_t) width * 4;

            for (int y = 0; y < height; ++y)
                std::memcpy (pixels.getLinePointer (y), source + (size_t) y * bytesPerRow, rowBytes);
        }

        // A video has no transparency, so nothing behind it needs painting once it shows a frame.
        setOpaque (true);
        repaint();
    }
   #endif

    String audioOutputDeviceID;
    VideoComponent::EndAction endAction = VideoComponent::EndAction::holdLastFrame;
    bool stoppedAtEnd = false;   // play() starts from 0 while this is set
    bool ended = false;          // reached the end, until the next `play()`, load, close or seek away from the end
    std::optional<double> seekTarget;   // target of the seek in progress
    uint64 lastSeekId = 0;

   #if JUCE_MAC
    Image frame;

    // Declared last, so that no frame is copied while the members above are destroyed.
    VBlankAttachment vBlankAttachment { this, [this] { updateFrame(); } };
   #endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Pimpl)
};
