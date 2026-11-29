#!/usr/bin/env python3
"""Local-only HTTP adapter; execution is performed by the C++ binary."""
import argparse, json, subprocess
from urllib.parse import urlsplit
from pathlib import Path
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
ROOT=Path(__file__).resolve().parent
p=argparse.ArgumentParser(); p.add_argument('--port',type=int,default=8000); p.add_argument('--binary',type=Path,default=ROOT/'build'/'mininpu'); args=p.parse_args()
binary=args.binary.resolve()
if not binary.is_file(): p.error(f'Build the C++ simulator first; missing {binary}')
class Handler(BaseHTTPRequestHandler):
 def reply(self,status,body,ctype='application/json; charset=utf-8'):
  self.send_response(status); self.send_header('Content-Type',ctype); self.send_header('Content-Length',str(len(body))); self.send_header('X-Content-Type-Options','nosniff'); self.end_headers(); self.wfile.write(body)
 def do_GET(self):
  if urlsplit(self.path).path in ('/','/index.html'): self.reply(200,(ROOT/'web'/'index.html').read_bytes(),'text/html; charset=utf-8')
  else: self.reply(404,b'{}')
 def do_POST(self):
  if urlsplit(self.path).path!='/api/run': return self.reply(404,b'{}')
  try:
   n=int(self.headers.get('Content-Length','0'))
   if not 0<n<=65536: raise ValueError('Request size must be 1–65536 bytes')
   payload=json.loads(self.rfile.read(n)); code=payload['program']
   if not isinstance(code,str): raise ValueError('program must be text')
   config=payload.get('config',{}); flags=[]
   if not isinstance(config,dict): raise ValueError('config must be an object')
   for key,default in [('lanes',4),('macs',16),('clock',1000)]:
    v=config.get(key,default)
    if type(v) is not int or not 1<=v<=65536: raise ValueError('invalid '+key)
    flags.extend(['--'+key,str(v)])
   r=subprocess.run([str(binary),*flags],input=code,text=True,capture_output=True,timeout=5)
   if r.returncode: return self.reply(400,json.dumps({'error':r.stderr.strip()}).encode())
   self.reply(200,r.stdout.encode())
  except (ValueError,KeyError,TypeError,subprocess.TimeoutExpired, OSError) as e: self.reply(400,json.dumps({'error':str(e)}).encode())
if __name__=='__main__':
 print(f'Open http://127.0.0.1:{args.port}',flush=True); ThreadingHTTPServer(('127.0.0.1',args.port),Handler).serve_forever()
