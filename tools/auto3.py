import subprocess, time, os
from PIL import Image
import numpy as np

ENV = dict(os.environ, DISPLAY=':99', LD_LIBRARY_PATH='/home/agent/rdp-root/usr/lib/x86_64-linux-gnu')
X = '/home/agent/rdp-root/usr/bin/xdotool'
PY = dict(os.environ, PYTHONPATH='/home/agent/pylib')
CLIP = '/home/agent/rdp-root/usr/bin/xclip'
WID = os.environ.get('WID', '66')

def cap(save=None):
    subprocess.run(['/home/agent/rdp-root/usr/bin/xwd','-root','-silent','-out','/home/agent/s.xwd'], env=ENV, timeout=10)
    subprocess.run(['python3','/home/agent/shot.py'], env=PY, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10)
    im = Image.open('/home/agent/s.png')
    crop = im.crop((0,0,768,720))
    if save: crop.save(save)
    g = np.asarray(crop.convert('L'))
    a = np.asarray(crop.convert('RGB'))
    red = int(((a[:,:,0]>150)&(a[:,:,1]<80)&(a[:,:,2]<80)).sum())
    title = int((g[260:320,60:400]>180).sum())
    return float(g.mean()), float(g.std()), red, title

def xdo(*args):
    subprocess.run([X, *args], env=ENV, timeout=10)

print('AUTO3 START', flush=True)
t0 = time.time()
typed = False
while time.time() - t0 < 3600:
    try:
        m, sd, red, title = cap()
    except Exception as e:
        print('cap err', e, flush=True); time.sleep(1); continue
    if 1200 < title < 3000 and m < 110:
        print(time.strftime('%H:%M:%S'), 'LOGIN DETECTED mean=%.1f title=%d' % (m, title), flush=True)
        cap('/home/agent/proof_auto_login_new.png')
        xdo('windowfocus', WID)
        # click the password field: it is not always auto-focused yet at detection time
        xdo('mousemove','150','480'); time.sleep(0.1)
        xdo('mousemove','194','483'); time.sleep(0.1)
        xdo('click','1'); time.sleep(0.35)
        # slow typing: game renders 3-5s frames under WARP; fast keys coalesce and lose chars
        xdo('type','--delay','120','ArT123'); time.sleep(0.4)
        cap('/home/agent/proof_auto_typed_new.png')
        xdo('key','--clearmodifiers','Return')
        time.sleep(0.25)
        cap('/home/agent/proof_auto_after_enter.png')
        typed = True
        break
    time.sleep(1.2)

if not typed:
    print('NO LOGIN DETECTED', flush=True)
else:
    # wait for red LEAK banner
    banner = False
    for i in range(120):
        m, sd, red, title = cap('/home/agent/proof_auto_spawn_new.png')
        print('post', i, 'mean=%.1f red=%d title=%d' % (m, red, title), flush=True)
        if red > 100:
            print('BANNER FOUND', flush=True)
            cap('/home/agent/proof_auto_banner_new.png')
            banner = True
            break
        if i == 12:
            # fallback: click the login button in case Enter was lost
            xdo('mousemove','194','539'); time.sleep(0.1); xdo('click','1')
        time.sleep(0.5)
    if banner:
        # spawn selection screen: mouse click is ignored (cursor recentred), key '1' picks option 1
        time.sleep(2.0)
        for i in range(150):
            xdo('key','--clearmodifiers','1')
            time.sleep(0.6)
            try:
                m, sd, red, title = cap()
            except Exception as e:
                print('cap err', e, flush=True); continue
            print('spawnwait', i, 'mean=%.1f red=%d' % (m, red), flush=True)
            if m > 60:
                break
        cap('/home/agent/proof_auto_world_new.png')
        print('SPAWN SELECTED', flush=True)
print('AUTO3 DONE', flush=True)
