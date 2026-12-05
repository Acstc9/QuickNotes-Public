import io, tempfile, unittest
from types import SimpleNamespace
from unittest.mock import patch
import notes

class Tests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root=notes.Path(self.tmp.name)
        p=patch.multiple(notes,ROOT=root,NOTE=root/'note.txt',CONFIG=root/'config.json')
        p.start()
        self.addCleanup(p.stop)

    def request(self,path='/note',tag='',method='GET',host='100.64.0.1:47831'):
        out=io.BytesIO()
        class Socket:
            def makefile(self,*a):
                return io.BytesIO(f'{method} {path} HTTP/1.0\r\nHost: {host}\r\nIf-None-Match: {tag}\r\n\r\n'.encode())
            def sendall(self,data):
                out.write(data)
        notes.Reader(Socket(),('100.64.0.2',1),SimpleNamespace(host='100.64.0.1:47831'))
        return out.getvalue().split(b'\r\n\r\n',1)

    def test_text(self):
        notes.publish('笔记 α'.encode())
        notes.publish(b'2',True)
        head,body=self.request()
        self.assertIn(b'200 OK',head)
        self.assertEqual(body,'笔记 α\n2'.encode())
        notes.publish(b'')
        self.assertEqual(self.request()[1],b'')

    def test_access(self):
        notes.publish(b'private')
        for args,status in [(('/../key',),404),(('/note','','POST'),501)]:
            head,body=self.request(*args)
            self.assertIn(str(status).encode(),head)
            self.assertNotIn(b'private',body)

    def test_limits(self):
        notes.publish(b'keep')
        for invalid in [b'\xff',b'x'*(notes.LIMIT+1)]:
            with self.assertRaises(ValueError):
                notes.publish(invalid)
        self.assertEqual(self.request()[1],b'keep')

    def test_revision(self):
        notes.publish(b'first')
        headers,body=self.request()
        tag=headers.split(b'ETag: ')[1].split(b'\r\n')[0].decode()
        headers,body=self.request(tag=tag)
        self.assertIn(b'304 Not Modified',headers)
        self.assertEqual(body,b'')
        notes.publish(b'second')
        self.assertEqual(self.request(tag=tag)[1],b'second')

    def test_host(self):
        notes.publish(b'private')
        for host in ['other.invalid', '100.64.0.1:47831\r\nHost: other.invalid']:
            head,body=self.request(host=host)
            self.assertIn(b'403 Forbidden',head)
            self.assertNotIn(b'private',body)

    def test_network(self):
        sock=SimpleNamespace(settimeout=lambda n:None)
        server=SimpleNamespace(allowed={'100.64.0.2','100.64.0.3'})
        for ip,ok in [('100.64.0.2',True),('100.64.0.3',True),
                      ('100.64.0.4',False),('192.0.2.1',False)]:
            self.assertEqual(notes.Server.verify_request(server,sock,(ip,1)),ok)

    @patch('notes.address',return_value='100.64.0.1')
    @patch('builtins.input',side_effect=['100.64.0.2，100.64.0.3', 'bad', '100.64.0.2', ''])
    def test_configure(self,read,detect):
        initial=('100.64.0.1',['100.64.0.2','100.64.0.3'])
        self.assertEqual(notes.settings(),initial)
        with self.assertRaises(ValueError):
            notes.configure()
        self.assertEqual(notes.settings(),initial)
        notes.configure()
        self.assertEqual(notes.settings()[1],['100.64.0.2'])
        notes.configure()
        with patch('sys.argv',['notes.py','serve']),patch('notes.Server') as server:
            notes.main()
            server.assert_not_called()

    def test_malformed(self):
        for data in ['{', 'null', '{}', '{"mac":"100.64.0.1","windows":"*"}',
                     '{"mac":"0.0.0.0","windows":[]}',
                     '{"mac":"100.64.0.1","windows":["100.64.0.1"]}',
                     '{"mac":"100.64.0.1","windows":["192.0.2.3"]}']:
            notes.CONFIG.write_text(data,encoding='utf-8')
            with self.assertRaises(ValueError):
                notes.settings()
