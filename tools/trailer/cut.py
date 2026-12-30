#!/usr/bin/env python3
"""撮ったカットをつなぎ、曲を足して1本にする。  python3 tools/trailer/cut.py 作業場所 出力.mp4   (ffmpeg)"""
import os,subprocess,sys
T=os.path.dirname(os.path.abspath(__file__));O=sys.argv[1];OUT=sys.argv[2];BAR=240/162
# GPU で書き出せるなら使う (x264 の10倍ほど速い)。X264=1 で使わない
VA='/dev/dri/renderD128';VA='' if os.getenv('X264') or not os.path.exists(VA) or subprocess.run(['ffmpeg','-v','quiet','-vaapi_device',VA,'-f','lavfi','-i','color=s=640x360:d=0.1','-vf','format=nv12,hwupload','-c:v','h264_vaapi','-f','null','-']).returncode else VA
ENC=['-c:v','h264_vaapi','-profile:v','high','-rc_mode','VBR','-b:v','12M','-maxrate','20M','-bufsize','30M'] if VA else ['-c:v','libx264','-preset','fast','-crf','20','-maxrate','14M','-bufsize','28M']
shots=[l.split()[:2] for l in open(T+'/shots.txt') if l.strip() and l[0]!='#'];at={};b=0
for n,k in shots:at[n]=(b*BAR,int(k)*BAR);b+=int(k)
END=b*BAR
I=[];FL=[];n=len(shots)
for s,_ in shots:I+=['-i',f'{O}/{s}.mp4']
for s,_ in shots:I+=['-i',f'{O}/{s}.wav']
FL.append(''.join(f'[{i}:v]' for i in range(n))+f'concat=n={n}:v=1:a=0[v0]');FL.append(''.join(f'[{n+i}:a]' for i in range(n))+f'concat=n={n}:v=0:a=1[fx]')
k=2*n
FL.append(f'[v0]fade=in:st=0:d=0.5,fade=out:st={END-.9:.3f}:d=0.9,format={"nv12,hwupload" if VA else "yuv420p"}[v]')
# 曲: 題の曲 → 162bpm の戦いの曲 (4小節目から。小節の頭をカットに合わせる) → とどめで切る → 勝ちの曲
A=at['01grok'][0];K=at['13kill'][0]+(241-178)/60;Z=at['14title'][0]
def m(name,*a):subprocess.run([T+'/shoot',f'{O}/{name}',*a],check=True);I.extend(['-i',f'{O}/{name}.wav'])
m('mus0','tune=0',f'len={int((A+3)*60)}');m('mus3','tune=3',f'len={int((K-A+8*BAR)*60)}');m('mus4','tune=4',f'len={int((END-Z+2)*60)}')
FL+=[f'[{k}:a]atrim=0:{A:.3f},afade=out:st={A-.12:.3f}:d=0.12[m0]',f'[{k+1}:a]atrim=start={4*BAR:.4f}:duration={K-A:.3f},asetpts=PTS-STARTPTS,afade=out:st={K-A-.05:.3f}:d=0.05,adelay={A*1000:.0f}[m3]',f'[{k+2}:a]atrim=0:{END-Z:.3f},adelay={Z*1000:.0f}[m4]',
     f'[m0][m3][m4]amix=inputs=3:normalize=0:duration=longest,volume=.85[mu]',f'[mu][fx]amix=inputs=2:normalize=0:duration=longest,aresample=48000,afade=out:st={END-1.2:.3f}:d=1.2,loudnorm=I=-15:TP=-1.5:LRA=11,aresample=48000,aformat=channel_layouts=stereo[a]']
subprocess.run(['ffmpeg','-v','error','-y',*(['-vaapi_device',VA] if VA else []),*I,'-filter_complex',';'.join(FL),'-map','[v]','-map','[a]','-t',f'{END:.3f}','-r','60',*ENC,'-c:a','aac','-b:a','192k','-movflags','+faststart',OUT],check=True)
print(f'{OUT}  {END:.1f} 秒  {os.path.getsize(OUT)/1e6:.1f} MB')
