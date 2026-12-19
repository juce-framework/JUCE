from configure_logger import configure_logger

from http.client import HTTPException
from logging import getLogger
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from json import dumps, loads
from os import environ
from shutil import copyfileobj
from time import sleep

logger = getLogger(__name__)
configure_logger(logger)

def log_failure(e):
    details = [repr(e)]
    if isinstance(e, HTTPError):
        details += [str(e.headers), e.read().decode('utf-8', errors='replace')]
    logger.warning('GitHub API access failed\n' + '\n'.join(details))

# A dropped connection is reported as an OSError or an HTTPException, depending
# on when it happens, and only some of these are wrapped in a URLError.
def with_retries(operation):
    num_attempts = 0
    while True:
        try:
            return operation()
        except (OSError, HTTPException) as e:
            num_attempts += 1
            if num_attempts == 3:
                log_failure(e)
                raise
            logger.debug(f'Request attempt {num_attempts} failed, retrying: {e!r}')
            sleep(10)

def open_github_api_request(path, method, data):
    url = f'https://api.github.com/repos/{environ["GITHUB_REPOSITORY"]}/{path}'
    logger.debug(f'Requesting GitHub API: {url}')
    serialised_data = dumps(data).encode('utf-8') if data else None
    if serialised_data:
        logger.debug(f'Data: {serialised_data}')
    req = Request(
        url=url,
        method=method,
        headers={
          'Accept': 'application/vnd.github+json',
          'X-GitHub-Api-Version': '2022-11-28'
        },
        data=serialised_data
    )
    req.add_unredirected_header('Authorization', f'Bearer {environ["GITHUB_API_TOKEN"]}')
    return urlopen(req)

def github_api_request(path, method='GET', data=None):
    return with_retries(lambda: open_github_api_request(path, method, data))

def json_github_api_request(path, method='GET', data=None):
    def request():
        with open_github_api_request(path, method, data) as response:
            return loads(response.read().decode('utf-8'))

    result = with_retries(request)
    logger.debug(f'GitHub API result: {result}')
    return result

def download_github_api_request(filename, path, method='GET', data=None):
    def request():
        with open_github_api_request(path, method, data) as response:
            with open(filename, 'wb') as f:
                copyfileobj(response, f)
                expected = response.headers.get('Content-Length')
                if expected is not None and f.tell() != int(expected):
                    raise HTTPException(f'Received {f.tell()} of {expected} bytes')

    with_retries(request)
    logger.debug(f'Downloaded to: {filename}')

