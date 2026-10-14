#!/usr/bin/env python3
"""Plot CSV response curves produced by simulate.py."""
import argparse
import csv
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('csvs',nargs='+',type=Path)
p.add_argument('--output',type=Path,default=Path('response.png'))
p.add_argument('--x-unit','-x', choices=['mip','pe'],default='mip',
               help='pe uses expected_pe: primary detected p.e. before SiPM saturation')
p.add_argument('--y-unit','-y', choices=['mip','pe'],default='mip',
               help='pe expresses measured charge as reconstructed p.e. equivalent')
a=p.parse_args()
fig,(ax,bx)=plt.subplots(2,1,figsize=(8,7),sharex=True,gridspec_kw={'height_ratios':[2,1]})
references=[]
for path in a.csvs:
    with path.open() as f: rows=list(csv.DictReader(f))
    truth=[float(r['true_mip']) for r in rows]
    reco=[float(r['mean_assumed_mip']) for r in rows]
    pe=[float(r['expected_pe']) for r in rows]
    mask=[i for i,v in enumerate(truth) if v>0 and pe[i]>0]
    if not mask: p.error(f'No positive input points in {path}')
    light_yield=[pe[i]/truth[i] if truth[i]>0 else 0 for i in range(len(rows))]
    x=pe if a.x_unit=='pe' else truth
    y=[reco[i]*light_yield[i] for i in range(len(rows))] if a.y_unit=='pe' else reco
    xx=[x[i] for i in mask]; yy=[y[i] for i in mask]
    line,=ax.plot(xx,yy,label=path.name.removesuffix('.response.csv'))
    # Normalize in MIP regardless of plotted units: y/x is not dimensionless
    # when only the horizontal axis is changed to p.e.
    bx.plot(xx,[reco[i]/truth[i] for i in mask],color=line.get_color())
    ideal=[pe[i] if a.y_unit=='pe' else truth[i] for i in mask]
    references.append((xx,ideal,line.get_color()))
slopes=[ideal[0]/xx[0] for xx,ideal,_ in references]
if all(abs(v-slopes[0])<=1e-10*abs(slopes[0]) for v in slopes):
    lo=min(min(xx) for xx,_,_ in references); hi=max(max(xx) for xx,_,_ in references)
    ax.plot([lo,hi],[lo*slopes[0],hi*slopes[0]],'k--',lw=1,label='linear reference')
else:
    for xx,ideal,color in references:
        ax.plot(xx,ideal,'--',color=color,lw=1,alpha=.6)
    ax.plot([],[],'k--',lw=1,label='linear references (per configuration)')
ylabel='Reconstructed p.e. equivalent' if a.y_unit=='pe' else 'Assumed Edep / MIP'
xlabel='Input detected p.e. (before SiPM saturation)' if a.x_unit=='pe' else 'True visible Edep / MIP'
ax.set(xscale='log',yscale='log',ylabel=ylabel,title='SiPM + ASIC response (linear MIP calibration)')
ax.legend(fontsize=8); ax.grid(True,which='both',alpha=.2)
bx.set(xscale='log',xlabel=xlabel,ylabel='Assumed / True',ylim=(0,1.4))
bx.grid(True,which='both',alpha=.2)
fig.tight_layout(); a.output.parent.mkdir(parents=True,exist_ok=True)
fig.savefig(a.output,dpi=180)
