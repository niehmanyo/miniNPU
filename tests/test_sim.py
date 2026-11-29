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
 def test_ai(self):
  def init(base,vs): return ''.join(f'MOVI R0,{v}\nSTORE R0,{base+i}\n' for i,v in enumerate(vs))
  code=init(0,[1,2,3,4])+init(100,[5,6,7,8])+'VADD 200,0,100,4\nVMUL 210,0,100,4\nVDOT R4,0,100,4\nMATMUL 300,0,100,2,2,2\nRELU 400,0,4\nHALT'
  r=run(code); self.assertEqual(r.returncode,0,r.stderr); t=json.loads(r.stdout)['trace']; m={w['address']:w['value'] for x in t for w in x['memoryWrites']}; self.assertEqual([m[i] for i in range(200,204)],[6,8,10,12]);self.assertEqual([m[i] for i in range(210,214)],[5,12,21,32]);self.assertEqual(t[-1]['registers'][4],70);self.assertEqual([m[i] for i in range(300,304)],[19,22,43,50]);self.assertEqual([m[i] for i in range(400,404)],[1,2,3,4]);
  r=subprocess.run([BIN,'--lanes','2','--macs','2'],input=code,text=True,capture_output=True);self.assertEqual(r.returncode,0,r.stderr);q=json.loads(r.stdout)['trace'];self.assertEqual(next(x['computeCycles'] for x in q if x['instruction'].startswith('VADD')),2);self.assertEqual(next(x['computeCycles'] for x in q if x['instruction'].startswith('MATMUL')),4)
 def test_overlap_and_errors(self):
  r=run('MOVI R0,2\nSTORE R0,0\nMOVI R0,3\nSTORE R0,1\nVADD 1,0,0,2\nHALT');self.assertEqual(r.returncode,0,r.stderr);self.assertEqual(json.loads(r.stdout)['trace'][-2]['memoryWrites'],[{'address':1,'value':4},{'address':2,'value':6}]);
  for code in ['VADD 0,1023,0,2','MATMUL 0,0,0,1024,1024,1024','RELU 0,0,0','MOVI R0,2147483647\nSTORE R0,0\nVADD 1,0,0,1']:
   self.assertNotEqual(run(code+'\nHALT').returncode,0)
if __name__=='__main__': unittest.main()
