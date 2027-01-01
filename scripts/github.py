"""Publish Git objects through GitHub REST when HTTPS push is unavailable."""
import base64
import json
from pathlib import Path
import subprocess
import sys

repo = 'logik93/LYRA-LGK'


def api(endpoint, **data):
    result = subprocess.check_output(
        ['gh', 'api', f'repos/{repo}/git/{endpoint}', '--input', '-'],
        input=json.dumps(data).encode())
    return json.loads(result)


def git(*args):
    return subprocess.check_output(['git', *args], text=True).strip()


def upload(path):
    data = base64.b64encode(Path(path).read_bytes()).decode()
    sha = api('blobs', encoding='base64', content=data)['sha']
    if sha != git('hash-object', path):
        raise ValueError(path)
    return dict(path=path, mode='100755' if Path(path).stat().st_mode & 0o111 else '100644',
                type='blob', sha=sha)


def tag(name, sha):
    api('refs', ref='refs/tags/' + name, sha=sha)


if __name__ == '__main__':
    version = sys.argv[1]
    files = sorted(Path('.').glob('*.zip')) + [Path('SHA256SUMS.txt')]
    tree = api('trees', tree=[upload(str(f)) for f in files])
    sha = api('commits', message=f'LYRA-LGK {version} VST3 and CLAP',
              tree=tree['sha'], parents=[])['sha']
    tag('downloads-v' + version, sha)
    print(sha)
