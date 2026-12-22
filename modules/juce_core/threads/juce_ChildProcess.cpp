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

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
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

namespace juce
{

ChildProcess::ChildProcess() {}
ChildProcess::~ChildProcess() {}

bool ChildProcess::isRunning() const
{
    return activeProcess != nullptr && activeProcess->isRunning();
}

int ChildProcess::readProcessOutput (void* dest, int numBytes)
{
    return activeProcess != nullptr ? activeProcess->read (dest, numBytes) : 0;
}

bool ChildProcess::kill()
{
    return activeProcess == nullptr || activeProcess->killProcess();
}

uint32 ChildProcess::getExitCode() const
{
    return activeProcess != nullptr ? activeProcess->getExitCode() : 0;
}

bool ChildProcess::waitForProcessToFinish (const int timeoutMs) const
{
    auto timeoutTime = Time::getMillisecondCounter() + (uint32) timeoutMs;

    do
    {
        if (! isRunning())
            return true;

        Thread::sleep (2);
    }
    while (timeoutMs < 0 || Time::getMillisecondCounter() < timeoutTime);

    return false;
}

String ChildProcess::readAllProcessOutput()
{
    MemoryOutputStream result;

    for (;;)
    {
        char buffer[512];
        auto num = readProcessOutput (buffer, sizeof (buffer));

        if (num <= 0)
            break;

        result.write (buffer, (size_t) num);
    }

    return result.toString();
}


//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

class ChildProcessTests final : public UnitTest
{
public:
    ChildProcessTests()
        : UnitTest ("ChildProcess", UnitTestCategories::threads)
    {}

    void runTest() override
    {
        beginTest ("Child Processes");

      #if JUCE_WINDOWS || JUCE_MAC || JUCE_LINUX || JUCE_BSD
        ChildProcess p;

       #if JUCE_WINDOWS
        expect (p.start ("tasklist"));
       #else
        expect (p.start ("ls /"));
       #endif

        auto output = p.readAllProcessOutput();
        expect (output.isNotEmpty());
      #endif

      #if JUCE_MAC || JUCE_LINUX || JUCE_BSD
        const auto runScript = [] (ChildProcess& process, const String& script)
        {
            return process.start (StringArray { "/bin/sh", "-c", script });
        };

        beginTest ("The exit code is kept after the process has ended");
        {
            ChildProcess process;
            expect (runScript (process, "exit 5"));
            expect (process.waitForProcessToFinish (5000));
            expectEquals ((int) process.getExitCode(), 5);

            expect (! process.isRunning());
            expectEquals ((int) process.getExitCode(), 5);
        }

        beginTest ("Asking for the exit code of a running process doesn't change it");
        {
            ChildProcess process;
            expect (runScript (process, "sleep 0.2; exit 5"));
            expectEquals ((int) process.getExitCode(), 0);
            expect (process.waitForProcessToFinish (5000));
            expectEquals ((int) process.getExitCode(), 5);
        }

        beginTest ("The pipe is only closed once");
        {
            auto process = std::make_unique<ChildProcess>();
            expect (runScript (*process, "echo output"));
            expectEquals (process->readAllProcessOutput(), String ("output\n"));

            errno = 0;
            process.reset();
            expect (errno != EBADF);
        }

        beginTest ("Open files aren't inherited");
        {
            const TemporaryFile file;
            const String contents ("file contents");
            expect (file.getFile().replaceWithText (contents));

            const FileInputStream stream (file.getFile());
            expect (stream.openedOk());

            ChildProcess process;
            expect (runScript (process, "for f in /dev/fd/[3-9] /dev/fd/[1-9][0-9]*; do if [ -f \"$f\" ]; then cat \"$f\"; fi; done"));
            expect (! process.readAllProcessOutput().contains (contents));
        }
      #endif
    }
};

static ChildProcessTests childProcessUnitTests;

#endif

} // namespace juce
