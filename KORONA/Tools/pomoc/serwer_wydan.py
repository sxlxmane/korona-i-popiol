"""Mały serwer do próby aktualizacji na własnym komputerze (obsługuje Range). python serwer_wydan.py <katalog> <port> [MB na sekundę]"""
import sys, os, re, time
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
K, PORT, MBS = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]) if len(sys.argv) > 3 else 0
class S(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def do_GET(self):
        n = os.path.basename(self.path.split('?')[0]); p = os.path.join(K, n)
        if not re.fullmatch(r'manifest\.json|paczka_\d+\.bin', n) or not os.path.exists(p): self.send_response(404); self.send_header('Content-Length', '0'); self.end_headers(); return
        r, a, b = self.headers.get('Range'), 0, os.path.getsize(p) - 1
        if r: a, b = (int(q) for q in re.fullmatch(r'bytes=(\d+)-(\d+)', r).groups())
        self.send_response(206 if r else 200); self.send_header('Content-Length', str(b - a + 1)); self.end_headers()
        with open(p, 'rb') as f:
            f.seek(a); z = b - a + 1
            while z > 0:
                d = f.read(min(z, 1 << 18)); self.wfile.write(d); z -= len(d)
                if MBS: time.sleep(len(d) / 1e6 / MBS * 4)
ThreadingHTTPServer(('127.0.0.1', PORT), S).serve_forever()
