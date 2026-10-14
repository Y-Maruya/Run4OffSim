#!/usr/bin/env python3
"""Resolve YAML configuration, compile the shared C++ model and run digitization."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import yaml

BASE = Path(__file__).resolve().parent
E_FC = 1.602176634e-4

class StrictLoader(yaml.SafeLoader):
    pass

def mapping(loader, node, deep=False):
    out = {}
    for key_node, value_node in node.value:
        key = loader.construct_object(key_node, deep=deep)
        if not isinstance(key, str):
            raise ValueError("YAML keys must be strings")
        if key in out:
            raise ValueError(f"Duplicate YAML key: {key}")
        out[key] = loader.construct_object(value_node, deep=deep)
    return out
StrictLoader.add_constructor(yaml.resolver.BaseResolver.DEFAULT_MAPPING_TAG, mapping)

def keys(node, allowed, where):
    if not isinstance(node, dict):
        raise ValueError(f"{where} must be a YAML mapping")
    unknown = set(node) - set(allowed)
    if unknown:
        raise ValueError(f"Unknown key(s) in {where}: {', '.join(sorted(unknown))}")

def number(value, name, minimum=0, positive=False):
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{name} must be numeric")
    value = float(value)
    if not math.isfinite(value) or (value <= minimum if positive else value < minimum):
        raise ValueError(f"Invalid {name}: {value}")
    return value

def integer(value, name, low, high):
    if type(value) is not int or not low <= value <= high:
        raise ValueError(f"{name} must be an integer in [{low}, {high}]")
    return value

def boolean(value, name):
    if type(value) is not bool:
        raise ValueError(f"{name} must be true or false")
    return value

def caloroc_range(cap, preset, allow):
    lo, hi = preset['capacitance_range_pf']
    outside = not lo <= cap <= hi
    if outside and not allow:
        raise ValueError(f"CALOROC1B: {cap:g} pF outside the published design range [{lo}, {hi}] pF; set asic.allow_extrapolation: true or supply asic.max_charge_pc")
    anchors = preset['charge_anchors']
    for c, q in anchors:
        if cap == c:
            return q, 'circuit_simulation_anchor', outside
    if cap < anchors[0][0]:
        c, q = anchors[0]
        return q*cap/c, 'proportional_extrapolation_below_first_anchor', outside
    if cap > anchors[-1][0]:
        c, q = anchors[-1]
        return q*cap/c, 'proportional_extrapolation_above_last_anchor', outside
    for (c0,q0),(c1,q1) in zip(anchors, anchors[1:]):
        if c0 < cap < c1:
            return q0+(q1-q0)*(cap-c0)/(c1-c0), 'linear_interpolation_of_circuit_simulations', outside
    raise ValueError("Cannot resolve CALOROC1B range")

def resolve(path):
    source = path.read_text(encoding='utf-8')
    raw = yaml.load(source, Loader=StrictLoader)
    keys(raw, ['seed','mip','sipm','asic','simulation'], 'config')
    hw = yaml.load((BASE/'hardware.yaml').read_text(), Loader=StrictLoader)
    mip, sipm, asic, sim = (raw.get(k, {}) for k in ['mip','sipm','asic','simulation'])
    keys(mip,['energy_mev'],'mip')
    keys(sipm,['model','pixels','capacitance_pf','gain_electrons_per_pixel','response_pe_per_mip','response_pe_per_mip_sigma','saturation'],'sipm')
    keys(asic,['model','max_charge_pc','noise_fc','threshold_fc','allow_extrapolation'],'asic')
    keys(sim,['fluctuations','curve'],'simulation')
    for section, key in [(mip,'energy_mev'), (sipm,'model'), (sipm,'response_pe_per_mip'), (asic,'model')]:
        if key not in section: raise ValueError(f"Missing required key: {key}")
    name, aname = sipm['model'], asic['model']
    if not isinstance(name,str) or not isinstance(aname,str): raise ValueError('Model names must be strings')
    if name != 'custom' and name not in hw['sipms']: raise ValueError(f"Unknown SiPM: {name}")
    if aname != 'custom' and aname not in hw['asics']: raise ValueError(f"Unknown ASIC: {aname}")
    s = dict(hw['sipms'].get(name,{}))
    for k in ['pixels','capacitance_pf']:
        if k in sipm: s[k] = sipm[k]
        if k not in s: raise ValueError(f"sipm.{k} required for custom model")
    s['pixels'] = integer(s['pixels'],'sipm.pixels',1,1000000000)
    s['capacitance_pf'] = number(s['capacitance_pf'],'sipm.capacitance_pf',positive=True)
    gain = sipm.get('gain_electrons_per_pixel',s.get('nominal_gain'))
    s['gain_electrons_per_pixel'] = number(gain,'sipm.gain_electrons_per_pixel',positive=True)
    s['response_pe_per_mip'] = number(sipm['response_pe_per_mip'],'sipm.response_pe_per_mip',positive=True)
    s['response_pe_per_mip_sigma'] = number(sipm.get('response_pe_per_mip_sigma',0),'sipm.response_pe_per_mip_sigma')
    spe_fc = number(s['gain_electrons_per_pixel']*E_FC,'derived.spe_charge_fc',positive=True)
    number(spe_fc*s['response_pe_per_mip'],'derived.charge_per_mip_fc',positive=True)
    s['model'] = name
    sat = sipm.get('saturation',{'model':'occupancy'})
    keys(sat,['model','threshold_pixels','scale','p0','p1','p2','p3','p4'],'sipm.saturation')
    stype = sat.get('model','occupancy')
    if stype not in ['none','occupancy','empirical']: raise ValueError('Unknown SiPM saturation model')
    if stype != 'empirical' and set(sat)-{'model'}: raise ValueError('Fit parameters require saturation.model: empirical')
    coeff = [float(s['pixels']),0.0,0.0,0.0,0.0]
    if stype == 'empirical':
        for i in range(5):
            if f'p{i}' not in sat: raise ValueError(f'empirical model requires p{i}')
            coeff[i] = number(sat[f'p{i}'],f'saturation.p{i}',minimum=-1e300)
        if coeff[0] <= 0 or not 0 <= coeff[1] <= 1 or coeff[2] < 0 or coeff[3] < -1 or coeff[4] <= -1:
            raise ValueError('Invalid empirical coefficients')
    s['saturation'] = {'model':stype,'threshold_pixels':number(sat.get('threshold_pixels',0),'threshold_pixels'),
                       'scale':number(sat.get('scale',1),'scale',positive=True),
                       **{f'p{i}':v for i,v in enumerate(coeff)}}
    preset = hw['asics'].get(aname,{})
    allow = boolean(asic.get('allow_extrapolation',False),'asic.allow_extrapolation')
    flags = []
    if 'max_charge_pc' in asic:
        qmax = number(asic['max_charge_pc'],'asic.max_charge_pc',positive=True)
        method = 'user_supplied_charge_range'; outside = False
        if 'CALOROC1B' in aname:
            lo,hi = preset['capacitance_range_pf']; outside = not lo <= s['capacitance_pf'] <= hi
    elif aname == 'custom': raise ValueError('custom ASIC requires max_charge_pc')
    elif 'CALOROC1B' in aname: qmax,method,outside = caloroc_range(s['capacitance_pf'],preset,allow)
    else: qmax = preset['max_charge_pc']; method = preset['evidence']; outside = False
    if outside: flags.append('CALOROC1B capacitance outside published design range; charge range is user-supplied or explicitly extrapolated')
    if 'CALOROC1B' in aname and method not in ['circuit_simulation_anchor','user_supplied_charge_range']:
        flags.append('CALOROC1B Qmax is estimated from circuit-simulation anchors, not a measured hardware limit')
    if aname == 'RADIOROC2': flags.append('RADIOROC2 uses a nominal charge-equivalent limit; validate for the chosen capacitance, shaping and external ADC')
    a = {'model':aname,'max_charge_pc':number(qmax,'resolved.max_charge_pc',positive=True),
         'noise_fc':number(asic.get('noise_fc',0),'asic.noise_fc'),
         'threshold_fc':number(asic.get('threshold_fc',0),'asic.threshold_fc'),
         'range_method':method,'outside_design_range':outside,'evidence':preset.get('evidence','user_supplied'),
         'source':preset.get('source','user_supplied'),'note':preset.get('note','')}
    if a['threshold_fc'] >= a['max_charge_pc']*1000: raise ValueError('threshold_fc must be below the maximum charge')
    if not math.isfinite(a['max_charge_pc']*1000): raise ValueError('Maximum charge overflow')
    fluctuations = boolean(sim.get('fluctuations',True),'simulation.fluctuations')
    curve = sim.get('curve',{})
    keys(curve,['min_mip','max_mip','points','samples_per_point','spacing'],'simulation.curve')
    curve = {'min_mip':number(curve.get('min_mip',0.01),'curve.min_mip'),
             'max_mip':number(curve.get('max_mip',1000),'curve.max_mip',positive=True),
             'points':integer(curve.get('points',200),'curve.points',2,1000000),
             'samples_per_point':integer(curve.get('samples_per_point',1000),'curve.samples_per_point',1,10000000),
             'spacing':curve.get('spacing','log')}
    if curve['spacing'] not in ['linear','log'] or curve['max_mip'] <= curve['min_mip']:
        raise ValueError('Invalid curve range/spacing')
    if curve['spacing']=='log' and curve['min_mip']<=0: raise ValueError('Log curve requires min_mip > 0')
    return {'schema_version':1,'seed':integer(raw.get('seed',12345),'seed',1,2**64-1),
            'mip':{'energy_mev':number(mip['energy_mev'],'mip.energy_mev',positive=True)},
            'sipm':s,'asic':a,'simulation':{'fluctuations':fluctuations,'curve':curve},
            'derived':{'spe_charge_fc':spe_fc,
                       'asic_max_fired_pe':number(a['max_charge_pc']*1000/spe_fc,'derived.asic_max_fired_pe',positive=True),
                       'asic_linear_equivalent_max_mip':number(a['max_charge_pc']*1000/(spe_fc*s['response_pe_per_mip']),'derived.asic_max_mip',positive=True)},
            'assumptions':['response_pe_per_mip is primary detected p.e. in the low-light limit, after PDE',
                           'uniform instantaneous illumination; no pixel recovery for occupancy model',
                           'gain and pe_per_mip are independent scan inputs; no automatic PDE versus bias correction',
                           'ideal calibrated charge response with hard clipping; no ASIC ADC/ToT quantization or transfer curve',
                           'no crosstalk, afterpulsing, dark counts, timing, pileup or dead time',
                           'linear MIP calibration; no inverse saturation correction'],
            'warnings':flags,'config_path':str(path.resolve()),'source_yaml':source,
            'sipm_source':hw['sipm_source']}

def flat_job(c, metadata):
    s,a,v = c['sipm'],c['asic'],c['simulation']; sat=s['saturation']; cv=v['curve']
    header = [c['seed'],c['mip']['energy_mev'],s['response_pe_per_mip'],s['response_pe_per_mip_sigma'],s['gain_electrons_per_pixel'],s['pixels'],
              s['capacitance_pf'],a['max_charge_pc']*1000,a['noise_fc'],a['threshold_fc'],
              ['none','occupancy','empirical'].index(sat['model']),int(v['fluctuations']),sat['threshold_pixels'],sat['scale']]
    return '\n'.join([' '.join(map(str,header)), ' '.join(str(sat[f'p{i}']) for i in range(5)),
                      ' '.join(map(str,[cv['min_mip'],cv['max_mip'],cv['points'],cv['samples_per_point'],int(cv['spacing']=='log')])),
                      str(metadata),''])

def build(with_root):
    compiler=shlex.split(os.environ.get('CXX','g++'))
    if not compiler or not shutil.which(compiler[0]): raise ValueError('C++ compiler unavailable; install g++ or set CXX')
    flags=['-std=c++17','-O2','-Wall','-Wextra','-pedantic']
    libs=[]
    if with_root:
        if not shutil.which('root-config'): raise ValueError('ROOT input requires ROOT and root-config on PATH')
        flags += ['-DAHCAL_WITH_ROOT'] + shlex.split(subprocess.check_output(['root-config','--cflags'],text=True))
        libs = shlex.split(subprocess.check_output(['root-config','--libs'],text=True))
    signature=hashlib.sha256((BASE/'engine.cpp').read_bytes()+(BASE/'response.hpp').read_bytes()+
                            json.dumps([compiler,flags,libs]).encode()).hexdigest()[:16]
    directory=BASE/'.build'; directory.mkdir(exist_ok=True)
    binary=directory/f'engine-{signature}'
    if not binary.exists():
        with tempfile.TemporaryDirectory(dir=directory) as td:
            tmp=Path(td)/'engine'
            subprocess.run(compiler+flags+[str(BASE/'engine.cpp'),'-o',str(tmp)]+libs,check=True)
            tmp.replace(binary)
    return binary

def output_path(input_path, tag, output_dir):
    name=input_path.name
    if input_path.suffix!='.root': raise ValueError('Input must be a .root file')
    if name.count('sim')==1: name=name.replace('sim',tag+'.digi',1)
    else: name=input_path.stem+'.'+tag+'.digi.root'
    return output_dir/name

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('configs',nargs='+',type=Path)
    parser.add_argument('--input',type=Path,help='ROOT treeEvt file; omit for response curves')
    parser.add_argument('--output-dir',type=Path,default=Path('results'))
    parser.add_argument('--overwrite',action='store_true')
    parser.add_argument('--resolve-only',action='store_true',help='Validate and save the resolved config without compiling')
    args=parser.parse_args()
    try:
        resolved=[(p,resolve(p)) for p in args.configs]
        if args.input and not args.input.is_file(): raise ValueError(f'Input does not exist: {args.input}')
        targets=[]; seen=set()
        for path,c in resolved:
            out=(output_path(args.input,path.stem,args.output_dir) if args.input else args.output_dir/(path.stem+'.response.csv'))
            meta=args.output_dir/(path.stem+'.resolved.json')
            for target in ([meta] if args.resolve_only else [out,meta]):
                abs_target=target.resolve()
                if abs_target in seen: raise ValueError(f'Output name collision: {target}')
                if args.input and abs_target==args.input.resolve(): raise ValueError('Output cannot equal input')
                if target.exists() and not args.overwrite: raise ValueError(f'Output exists: {target}; use --overwrite')
                seen.add(abs_target)
            targets.append((out,meta))
        args.output_dir.mkdir(parents=True,exist_ok=True)
        binary=None if args.resolve_only else build(bool(args.input))
        for (path,c),(out,meta) in zip(resolved,targets):
            for warning in c['warnings']: print('Model note: '+warning,file=sys.stderr)
            with tempfile.TemporaryDirectory(dir=args.output_dir) as td:
                td=Path(td); metadata=td/'config.json'; metadata.write_text(json.dumps(c,indent=2,allow_nan=False)+'\n')
                if not args.resolve_only:
                    job=td/'job.txt'; job.write_text(flat_job(c,metadata))
                    temporary_out=td/out.name
                    command=[str(binary),str(job),'root',str(args.input.resolve()),str(temporary_out)] if args.input else [str(binary),str(job),'curve',str(temporary_out)]
                    subprocess.run(command,check=True)
                    temporary_out.replace(out)
                metadata.replace(meta)
            d=c['derived']
            print(f"{path.name}: Qmax={c['asic']['max_charge_pc']:.6g} pC, SPE={d['spe_charge_fc']:.6g} fC, max={d['asic_max_fired_pe']:.6g} fired-p.e. equivalent")
            print(meta if args.resolve_only else out)
        return 0
    except (ValueError,OSError,yaml.YAMLError,subprocess.CalledProcessError) as e:
        print('simulate.py: '+str(e),file=sys.stderr); return 1
if __name__=='__main__': sys.exit(main())
