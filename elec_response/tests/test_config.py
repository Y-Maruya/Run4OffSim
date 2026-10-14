import copy
import csv
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import yaml
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import simulate

class Checks(unittest.TestCase):
    def setUp(self):
        self.raw=yaml.safe_load((simulate.BASE/'configs/1315_h2.yaml').read_text())
    def get(self,raw):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/'cfg.yaml';p.write_text(yaml.safe_dump(raw));return simulate.resolve(p)
    def test_presets_and_units(self):
        c=self.get(self.raw)
        self.assertEqual(c['sipm']['pixels'],7284)
        self.assertEqual(c['sipm']['response_pe_per_mip_sigma'],0.8)
        self.assertAlmostEqual(c['derived']['spe_charge_fc'],57.678358824,places=9)
        self.assertAlmostEqual(c['derived']['asic_max_fired_pe'],5548.008066,places=4)
    def test_caloroc_evidence_and_extrapolation(self):
        raw=copy.deepcopy(self.raw);raw['asic']={'model':'CALOROC1B'}
        with self.assertRaises(ValueError):self.get(raw)
        raw['asic']['allow_extrapolation']=True
        c=self.get(raw);self.assertTrue(c['asic']['outside_design_range'])
        self.assertAlmostEqual(c['asic']['max_charge_pc'],190*100/560)
        raw['sipm']['model']='S14160-3015PS';raw['asic']['allow_extrapolation']=False
        c=self.get(raw);self.assertFalse(c['asic']['outside_design_range'])
        self.assertAlmostEqual(c['asic']['max_charge_pc'],190*530/560)
        raw['sipm']['capacitance_pf']=2500
        self.assertEqual(self.get(raw)['asic']['max_charge_pc'],770)
        raw['sipm']['capacitance_pf']=10000
        self.assertEqual(self.get(raw)['asic']['max_charge_pc'],3100)
    def test_bad_configs(self):
        cases=[]
        r=copy.deepcopy(self.raw);r['sipm']['gain_electrons_per_pixel']=-1;cases.append(r)
        r=copy.deepcopy(self.raw);r['asic']['noise_fc']=float('nan');cases.append(r)
        r=copy.deepcopy(self.raw);r['sipm']['typo']=13;cases.append(r)
        r=copy.deepcopy(self.raw);r['simulation']['fluctuations']='false';cases.append(r)
        r=copy.deepcopy(self.raw);r['sipm']['pixels']=7284.0;cases.append(r)
        r=copy.deepcopy(self.raw);r['sipm']['response_pe_per_mip_sigma']=-1;cases.append(r)
        for r in cases:
            with self.subTest(r=r),self.assertRaises(ValueError):self.get(r)
        with self.assertRaises(ValueError):yaml.load('seed: 1\nseed: 2\n',Loader=simulate.StrictLoader)
    def test_cli_reproducibility_and_collision(self):
        with tempfile.TemporaryDirectory() as td:
            td=Path(td);p=td/'cfg.yaml';raw=copy.deepcopy(self.raw)
            raw['simulation']['curve']['points']=12;raw['simulation']['curve']['samples_per_point']=100
            raw['sipm']['response_pe_per_mip_sigma']=2
            p.write_text(yaml.safe_dump(raw))
            for name in ['a','b']:
                subprocess.run([sys.executable,str(simulate.BASE/'simulate.py'),str(p),'--output-dir',str(td/name)],check=True,capture_output=True)
            self.assertEqual((td/'a/cfg.response.csv').read_bytes(),(td/'b/cfg.response.csv').read_bytes())
            with (td/'a/cfg.response.csv').open() as stream:
                rows=list(csv.DictReader(stream))
            self.assertEqual(len(rows),12)
            c=json.loads((td/'a/cfg.resolved.json').read_text());self.assertEqual(c['seed'],12345)
            self.assertEqual(c['sipm']['response_pe_per_mip_sigma'],2)
            result=subprocess.run([sys.executable,str(simulate.BASE/'simulate.py'),str(p),'--output-dir',str(td/'a')],capture_output=True)
            self.assertNotEqual(result.returncode,0)
if __name__=='__main__':unittest.main()
