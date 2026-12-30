#!/usr/bin/env python3
"""src/lang.c の訳の漏れと、書式 (%s %d) の食い違い、字の漏れを調べる (make test から呼ぶ。標準の Python だけで動く)"""
import glob,os,re,sys
r=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));bad=0
LIT=r'"(?:\\.|[^"\\])*"'
def lits(s):
    s=re.sub(LIT+r"|/\*.*?\*/|//[^\n]*",lambda m:m.group(0) if m.group(0)[0]=='"' else '',s,flags=re.S)
    return [m.group(0)[1:-1] for m in re.finditer(LIT,s)]
def err(*a):
    global bad;bad+=1;print('訳:',*a)
T=open(r+'/src/lang.c',encoding='utf8').read();body=T[T.index('L[][3]'):T.index('#define HN')];q=lits(body)
if len(q)%3:sys.exit('訳の表の並びが3つ組でない')
rows=[q[i:i+3] for i in range(0,len(q),3)];key={}
for a in rows:
    if a[0] in key:err('同じ文が2つ',a[0])
    key[a[0]]=a;f=[re.findall(r'%[-+0-9.*]*[a-z%]',x) for x in a]
    if f[0]!=f[1] or f[0]!=f[2]:err('書式が違う',a)
    if any(not x for x in a):err('空の訳',a)
    if '\\n' not in a[0] and any(len(x.encode())>159 for x in a):err('長すぎる (say と描画の入れ物は160)',a)
    if re.search(r'[\u3040-\u30ff\u4e00-\u9fff]',a[1].replace('危','').replace('鯨鯨...','')):err('英語に和文',a[1])
    if re.search(r'[\u3040-\u309f\u30a1-\u30fa]',a[2]):err('中国語にかな',a[2])
cps=set(map(int,re.search(r'font_cp\[FONT_N\]=\{([^}]*)\}',open(r+'/src/font.h',encoding='utf8').read()).group(1).split(',')))
miss={c for a in rows for x in a for c in x if ord(c)>126 and ord(c) not in cps}
if miss:err('字が無い (make font)',''.join(sorted(miss)))
SKIP={'頂点','字の絵に入りきらない','保存した設定と記録が読めなくなる'} # 画面に出ないもの
used=set()
for f in glob.glob(r+'/src/*.[ch]')+glob.glob(r+'/src3/*.[ch]')+glob.glob(r+'/srcgl/*.[ch]'):
    if os.path.basename(f) in('lang.c','font.h',):continue
    for x in lits(open(f,encoding='utf8').read()):
        used.add(x)
        if re.search(r'[\u3041-\u30ff\u4e00-\u9fff]',x) and x not in key and x not in SKIP and x not in('鯨鯨...','危') and not x.startswith('#'):err('訳が無い',os.path.basename(f),x)
for k in key:
    if k not in used:err('使われていない',k)
print('訳: %d 文、問題 %d'%(len(rows),bad));sys.exit(bad>0)
