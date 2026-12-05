"""Standard-library end-to-end HTTP test. Run: python tests/test_api.py"""
import json
import subprocess
import sys
import time
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    server = subprocess.Popen([sys.executable, str(ROOT / 'tools/serve.py'), '--no-browser', '--port', '18765'], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    base = 'http://127.0.0.1:18765'
    try:
        # Wait for this server's own readiness line, not an unrelated process on the port.
        line = server.stdout.readline()
        assert 'AeroRoute running' in line, line + server.stderr.read()
        def command(cmd):
            req = urllib.request.Request(base + '/api/command', data=json.dumps({'command': cmd}).encode(), headers={'Content-Type': 'application/json'})
            with urllib.request.urlopen(req, timeout=15) as resp:
                return json.load(resp)
        with urllib.request.urlopen(base + '/', timeout=5) as resp:
            assert b'AeroRoute' in resp.read()
        with urllib.request.urlopen(base + '/api/status', timeout=5) as resp:
            assert json.load(resp)['metrics']['total'] == 0
        assert command('demo')['metrics']['total'] == 7
        assert not command('add BAG-101 A pass')['ok']
        assert not command('fail 99')['ok']
        assert not command('reset 4')['ok']
        assert command('fail 1')['edges'][1]['up'] is False
        result = command('run')
        assert result['metrics']['delivered'] == 6 and result['metrics']['held'] == 1
        assert result['metrics']['reroutes'] > 0
        assert command('repair 1')['edges'][1]['up'] is True
        assert command('reset 0')['policy'] == 0
        assert command('add NEW-1 C pass')['ok']
        result = command('run')
        assert result['bags'][0]['node'] == 9 and result['bags'][0]['cleared']
        print('PASS: static files, live native API, demo, invalid inputs, duplicate rejection, failure recovery, reset and destination')
    finally:
        server.terminate()
        server.communicate(timeout=10)


if __name__ == '__main__':
    main()
