import urllib.request,os
from concurrent.futures import ThreadPoolExecutor
B="https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/"
N="E1 G#1 C2 E2 G#2 C3 E3 G#3 C4 E4 G#4 C5 E5 G#5 C6 E6 G#6 C7".split()
def g(f):
    p='src/'+f
    if os.path.exists(p): return
    for k in range(3):
        try:
            d=urllib.request.urlopen(B+f.replace('#','%23'),timeout=60).read(); open(p,'wb').write(d); return
        except Exception as e: err=e
    print('fail',f,err)
with ThreadPoolExecutor(6) as ex: list(ex.map(g,[f"JHPiano_Sus_Close_{n}_vl{v}_rr1.wav" for n in N for v in (2,4)]))
