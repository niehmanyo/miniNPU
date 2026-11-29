import json, subprocess, sys, unittest
BIN=sys.argv.pop(1)
def run(s): return subprocess.run([BIN],input=s,text=True,capture_output=True)
class Tests(unittest.TestCase):
 def test_program(self):
  r=run('MOVI R0, 10\nMOVI R1, 20\nADD R2,R0,R1\nMUL R3,R2,R1\nSTORE R3,100\nLOAD R4,100\nHALT'); self.assertEqual(r.returncode,0,r.stderr); t=json.loads(r.stdout)['trace']; self.assertEqual(t[-1]['registers'][:5],[10,20,30,600,600]); self.assertEqual(t[-1]['cycles'],16); self.assertEqual(t[-3]['writeAddress'],100); self.assertTrue(t[-1]['halted'])
 def test_sub(self): self.assertEqual(json.loads(run('MOVI R0,-5\nMOVI R1,2\nSUB R2,R0,R1\nHALT').stdout)['trace'][-1]['registers'][2],-7)
 def test_invalid(self):
  for s in ['LOAD R16,0\nHALT','STORE R0,1024\nHALT','MOVI R0,2147483648\nHALT','ADD R0,R1\nHALT','MOVI R0,1','HALT\nHALT','NOPE\nHALT','LOAD R0,-1\nHALT','MOVI R0,1x\nHALT','MOVI R0,2147483647\nMOVI R1,1\nADD R2,R0,R1\nHALT']:
   with self.subTest(s=s): self.assertNotEqual(run(s).returncode,0)
 def test_zero(self): self.assertEqual(json.loads(run('LOAD R0,0\nHALT').stdout)['trace'][-1]['registers'][0],0)
if __name__=='__main__': unittest.main()
