"""Local dashboard: Python stdlib HTTP bridge to a single native C process."""
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
import argparse
import json
import os
import shutil
import subprocess
import threading
import webbrowser

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / ('aeroroute.exe' if os.name == 'nt' else 'aeroroute')
SOURCES = [ROOT / 'src' / (name + '.c') for name in ('main', 'engine', 'heap', 'output')]


def build():
    compiler = shutil.which('gcc') or shutil.which('clang')
    if not compiler:
        raise SystemExit('Install GCC (Windows: MSYS2 UCRT64) or Clang and add it to PATH. See README.md.')
    subprocess.run([compiler, '-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-I', str(ROOT / 'include'), *map(str, SOURCES), '-o', str(EXE)], check=True)


class Bridge:
    def __init__(self):
        self.lock = threading.Lock()
        self.proc = subprocess.Popen([str(EXE), '--json'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, encoding='utf-8', bufsize=1)

    def command(self, command):
        if not isinstance(command, str) or not command.strip() or len(command) > 200 or any(c in command for c in '\r\n\x00') or command.strip().split()[0] == 'quit':
            raise ValueError('Invalid command')
        with self.lock:
            self.proc.stdin.write(command + '\n')
            self.proc.stdin.flush()
            line = self.proc.stdout.readline()
            if not line:
                raise RuntimeError('C engine stopped; restart server.')
            return json.loads(line)

    def close(self):
        with self.lock:
            if self.proc.poll() is None:
                self.proc.terminate()
                self.proc.wait(timeout=5)
            self.proc.stdin.close()
            self.proc.stdout.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=8765)
    parser.add_argument('--no-browser', action='store_true')
    parser.add_argument('--no-build', action='store_true', help='Use previously built executable')
    args = parser.parse_args()
    if not args.no_build:
        build()
    if not EXE.is_file():
        raise SystemExit('Executable missing; run without --no-build.')
    bridge = Bridge()

    class Handler(SimpleHTTPRequestHandler):
        def __init__(self, *a, **kw):
            super().__init__(*a, directory=str(ROOT / 'frontend'), **kw)

        def send_json(self, payload, status=200):
            data = json.dumps(payload).encode('utf-8')
            self.send_response(status)
            self.send_header('Content-Type', 'application/json; charset=utf-8')
            self.send_header('Content-Length', str(len(data)))
            self.send_header('Cache-Control', 'no-store')
            self.end_headers()
            self.wfile.write(data)

        def do_GET(self):
            if self.path == '/api/status':
                try:
                    self.send_json(bridge.command('status'))
                except (OSError, RuntimeError, ValueError) as exc:
                    self.send_json({'ok': False, 'message': str(exc)}, 500)
            elif self.path.startswith('/api/'):
                self.send_error(404)
            else:
                super().do_GET()

        def do_POST(self):
            if self.path != '/api/command':
                self.send_error(404)
                return
            # No cross-origin API access; localhost dashboard only.
            origin = self.headers.get('Origin')
            if origin and origin != f'http://{self.headers.get("Host")}':
                self.send_json({'ok': False, 'message': 'Invalid origin'}, 403)
                return
            try:
                size = int(self.headers.get('Content-Length', '0'))
                if not 0 < size <= 4096:
                    raise ValueError('Invalid request length')
                payload = json.loads(self.rfile.read(size))
                if not isinstance(payload, dict):
                    raise ValueError('Expected JSON object')
                self.send_json(bridge.command(payload.get('command')))
            except (ValueError, TypeError) as exc:
                self.send_json({'ok': False, 'message': str(exc)}, 400)
            except (OSError, RuntimeError) as exc:
                self.send_json({'ok': False, 'message': str(exc)}, 500)

    try:
        with ThreadingHTTPServer(('127.0.0.1', args.port), Handler) as server:
            url = f'http://127.0.0.1:{server.server_port}'
            print(f'AeroRoute running at {url}\nPress Ctrl+C to stop.', flush=True)
            if not args.no_browser:
                webbrowser.open(url)
            server.serve_forever()
    except KeyboardInterrupt:
        print('\nStopping AeroRoute.')
    finally:
        bridge.close()


if __name__ == '__main__':
    main()
