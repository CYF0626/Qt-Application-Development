"""Black-box tests against the real Qt server, not a Python replacement."""
import argparse,json,os,socket,struct,subprocess,time,unittest
from pathlib import Path

P=argparse.ArgumentParser();P.add_argument('--server',required=True);P.add_argument('--evidence',default='evidence');args,rest=P.parse_known_args()
EXE=Path(args.server).resolve();OUT=Path(args.evidence).resolve();OUT.mkdir(parents=True,exist_ok=True)

class Peer:
    def __init__(self,port):
        self.s=socket.create_connection(('127.0.0.1',port),timeout=3);self.s.settimeout(3);self.buf=b'';self.events=[]
    def send(self,obj):self.s.sendall(json.dumps(obj,ensure_ascii=False).encode()+b'\n')
    def read(self):
        while b'\n' not in self.buf:
            chunk=self.s.recv(65536)
            if not chunk:raise EOFError('server closed')
            self.buf+=chunk
        line,self.buf=self.buf.split(b'\n',1);obj=json.loads(line);self.events.append(obj);return obj
    def until(self,typ,pred=lambda x:True):
        end=time.monotonic()+4
        while time.monotonic()<end:
            v=self.read()
            if v.get('type')==typ and pred(v):return v
        raise AssertionError('Expected '+typ)
    def login(self,name):
        self.send({'type':'hello','name':name});v=self.until('welcome');self.id=v['id'];return self
    def close(self):self.s.close()

class ChatTests(unittest.TestCase):
    def setUp(self):
        self.assertTrue(EXE.is_file(),'Qt ChatServer executable must be implemented and built')
        with socket.socket() as s:s.bind(('127.0.0.1',0));self.port=s.getsockname()[1]
        self.peers=[];self.launch()
    def launch(self):
        self.proc=subprocess.Popen([str(EXE),'--headless','--port',str(self.port),'--log',str(OUT/(self._testMethodName+'.log'))],stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
        end=time.monotonic()+8
        while time.monotonic()<end:
            if self.proc.poll() is not None:raise AssertionError('server exited: '+self.proc.stderr.read().decode(errors='replace'))
            try:
                with socket.create_connection(('127.0.0.1',self.port),timeout=.15):return
            except OSError:time.sleep(.05)
        self.fail('server failed to listen')
    def peer(self,name):
        p=Peer(self.port).login(name);self.peers.append(p);return p
    def users(self,p,n):return p.until('users',lambda x:len(x['users'])==n)['users']
    def tearDown(self):
        for p in getattr(self,'peers',[]):p.close()
        if hasattr(self,'proc'):
            self.proc.terminate();self.proc.wait(timeout=5)
            err=self.proc.stderr.read().decode(errors='replace')
            self.proc.stderr.close()
            self.assertNotIn('QSocketNotifier:',err);self.assertNotIn('Cannot create children',err)
    def test_three_clients_broadcast_and_private(self):
        a,b,c=[self.peer(n) for n in ('陈奕锋','同学A','同学B')]
        lists=[self.users(p,3) for p in (a,b,c)];self.assertEqual(lists[0],lists[1]);self.assertEqual(lists[1],lists[2])
        a.send({'type':'chat','text':'你好，全体成员','to':'*'})
        ms=[p.until('message') for p in (a,b,c)];self.assertTrue(all(m['text']=='你好，全体成员' for m in ms));self.assertEqual(len({m['seq'] for m in ms}),1)
        a.send({'type':'chat','text':'仅发给B','to':b.id})
        for p in (a,b):self.assertEqual(p.until('message')['scope'],'private')
        c.s.settimeout(.3)
        with self.assertRaises(socket.timeout):c.read()
    def test_exit_and_abrupt_reset_keep_lists_consistent(self):
        a,b,c=[self.peer(n) for n in ('A','B','C')]
        for p in (a,b,c):self.users(p,3)
        b.send({'type':'bye'});b.close();self.assertEqual({u['name'] for u in self.users(a,2)},{'A','C'})
        c.s.setsockopt(socket.SOL_SOCKET,socket.SO_LINGER,struct.pack('hh',1,0));c.close()
        self.assertEqual([u['name'] for u in self.users(a,1)],['A']);self.assertIsNone(self.proc.poll())
    def test_fast_messages_exactly_once(self):
        a,b,c=[self.peer(n) for n in ('A','B','C')]
        for p in (a,b,c):self.users(p,3)
        for i in range(120):a.send({'type':'chat','text':f'burst-{i}','to':'*'})
        for p in (a,b,c):
            got=[p.until('message') for _ in range(120)]
            self.assertEqual([v['text'] for v in got],[f'burst-{i}' for i in range(120)])
            self.assertEqual(len({v['seq'] for v in got}),120)
            p.s.settimeout(.2)
            with self.assertRaises(socket.timeout):p.read()
    def test_fragmented_and_coalesced_frames_and_bad_json(self):
        a=self.peer('A');self.users(a,1)
        frame=json.dumps({'type':'chat','text':'分包测试','to':'*'},ensure_ascii=False).encode()+b'\n'
        a.s.sendall(frame[:8]);time.sleep(.05);a.s.sendall(frame[8:]);self.assertEqual(a.until('message')['text'],'分包测试')
        a.s.sendall(b'{bad}\n');self.assertEqual(a.until('error')['type'],'error')
        a.s.sendall(b'{"type":"chat","text":"one"}\n{"type":"chat","text":"two"}\n')
        self.assertEqual([a.until('message')['text'] for _ in range(2)],['one','two'])
    def test_stop_restart_and_reconnect(self):
        a=self.peer('A');self.users(a,1);self.proc.terminate();self.proc.wait(timeout=5)
        self.proc.stderr.read();self.proc.stderr.close()
        a.s.settimeout(3)
        try:self.assertEqual(a.s.recv(1),b'')
        except ConnectionResetError:pass  # Windows TerminateProcess closes TCP with RST.
        a.close();self.launch()
        b=self.peer('A');self.assertEqual([u['name'] for u in self.users(b,1)],['A'])
    def test_duplicate_name_is_rejected(self):
        a=self.peer('A');self.users(a,1);b=Peer(self.port);self.peers.append(b);b.send({'type':'hello','name':'A'})
        self.assertEqual(b.until('error')['type'],'error');self.assertIsNone(self.proc.poll())
    def test_oversized_frame_only_disconnects_offender(self):
        a=self.peer('A');self.users(a,1);bad=Peer(self.port);self.peers.append(bad)
        bad.s.sendall(b'x'*66000);self.assertEqual(bad.until('error')['code'],'frame_size')
        a.send({'type':'chat','text':'合法连接仍可广播'})
        self.assertEqual(a.until('message')['text'],'合法连接仍可广播');self.assertIsNone(self.proc.poll())

if __name__=='__main__':unittest.main(argv=['test_chat.py']+rest,verbosity=2)
