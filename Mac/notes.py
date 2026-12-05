"""QuickNotes. Run with Python 3.9+ on macOS."""
import argparse, hashlib, ipaddress, json, os, shutil, subprocess, sys, tempfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent
NOTE = ROOT / 'note.txt'
CONFIG = ROOT / 'config.json'
NET = ipaddress.ip_network('100.64.0.0/10')
LIMIT = 1024 * 1024

def publish(data, append=False):
    if append and NOTE.exists():
        old = NOTE.read_bytes()
        data = old + (b'\n' if old and not old.endswith(b'\n') else b'') + data
    data.decode('utf-8')
    if b'\0' in data:
        raise ValueError('NUL is not valid note text')
    if len(data) > LIMIT:
        raise ValueError('Note exceeds 1 MiB')
    save(NOTE, data)

def save(path, data):
    with tempfile.NamedTemporaryFile(dir=ROOT, prefix='.quicknotes-', delete=False) as f:
        f.write(data)
    os.replace(f.name, path)

def address():
    for exe in [shutil.which('tailscale'), '/opt/homebrew/bin/tailscale',
                '/Applications/Tailscale.app/Contents/MacOS/Tailscale']:
        if not exe or not os.access(exe, os.X_OK):
            continue
        try:
            raw = subprocess.check_output([exe,'ip','-4'], timeout=4,
                                          stderr=subprocess.DEVNULL).decode().strip()
            if ipaddress.ip_address(raw) in NET:
                return raw
        except (OSError, ValueError, subprocess.SubprocessError):
            pass
    return input('输入这台 Mac 的 Tailscale IPv4 地址：').strip()

def checked_ip(value):
    if not isinstance(value, str) or ipaddress.ip_address(value) not in NET:
        raise ValueError('Expected a Tailscale IPv4 address')
    return str(ipaddress.ip_address(value))

def validate(config):
    if not isinstance(config, dict) or not isinstance(config.get('windows'), list):
        raise ValueError('Invalid config.json. Run python3 notes.py configure')
    mac = checked_ip(config.get('mac'))
    peers = sorted({checked_ip(ip) for ip in config['windows']})
    if mac in peers:
        raise ValueError('The Mac address cannot also be a Windows address')
    return mac, peers

def configure():
    mac = checked_ip(address())
    print('请在每台 Windows 的 QuickNotes 中填写这个 Mac 地址：', mac)
    if CONFIG.exists():
        try:
            _, old = validate(json.loads(CONFIG.read_text(encoding='utf-8')))
            print('当前允许的 Windows：', ', '.join(old) or '无')
        except ValueError:
            print('将替换原有无效配置。')
    raw = input('输入要保留的所有 Windows Tailscale IPv4，以空格或逗号分隔。留空取消全部授权：')
    peers = raw.replace('，', ' ').replace(',', ' ').split()
    mac, peers = validate(dict(mac=mac, windows=peers))
    data = json.dumps(dict(mac=mac, windows=peers), indent=2) + '\n'
    save(CONFIG, data.encode('utf-8'))
    return mac, peers

def settings():
    if not CONFIG.exists():
        return configure()
    return validate(json.loads(CONFIG.read_text(encoding='utf-8')))

class Reader(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.headers.get_all('Host') != [self.server.host]:
            return self.send_error(403)
        if self.path != '/note':
            return self.send_error(404)
        try:
            with NOTE.open('rb') as f:
                data = f.read(LIMIT+1)
            if len(data) > LIMIT:
                return self.send_error(413)
            data.decode('utf-8')
        except (OSError, UnicodeError):
            return self.send_error(503)
        tag = '"' + hashlib.blake2s(data, digest_size=12).hexdigest() + '"'
        if self.headers.get('If-None-Match') == tag:
            self.send_response(304)
            self.send_header('ETag', tag)
            self.end_headers()
            return
        self.send_response(200)
        self.send_header('ETag', tag)
        self.send_header('Content-Type','text/plain; charset=utf-8')
        self.send_header('Cache-Control','no-store')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)

class Server(ThreadingHTTPServer):
    def __init__(self, mac, peers):
        self.host = mac + ':47831'
        self.allowed = frozenset(peers)
        super().__init__((mac, 47831), Reader)

    def verify_request(self, request, client):
        request.settimeout(6)
        return client[0] in self.allowed

def main():
    p = argparse.ArgumentParser()
    p.add_argument('action',choices=['serve','configure','set','append'])
    action = p.parse_args().action
    if action == 'configure':
        configure()
        print('已保存。请停止并重新启动服务使新设置生效。')
        return
    if action != 'serve':
        publish(sys.stdin.buffer.read(LIMIT+1), action == 'append')
        print('Saved locally:', NOTE)
        return
    ip, peers = settings()
    if not peers:
        print('无获准的 Windows，服务未启动。运行 python3 notes.py configure 重新配置。')
        return
    if not NOTE.exists():
        publish((ROOT / 'example.txt').read_bytes())
    with Server(ip, peers) as server:
        print('QuickNotes  |  Mac IP', ip)
        print('允许读取同一页笔记的 Windows：', ', '.join(peers))
        print('保持此窗口运行，按 Ctrl+C 停止。')
        server.serve_forever()

if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (OSError,ValueError,EOFError) as exc:
        sys.exit('QuickNotes: ' + str(exc))
