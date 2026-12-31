#!/usr/bin/env python3
"""reccut.py <folder of rec.sh> : cuts what was recorded between the green pictures into <folder>/take1.mkv, take2.mkv ... (picture and sound together)."""
import glob, os, re, subprocess, sys
import numpy as np
LATE = float(os.environ.get('LATE', '0'))        # seconds the sound file lies behind the pictures (found with -DLL_RECBEEP)
def run(*a): return subprocess.run(a, check=True, capture_output=True).stdout
def greens(v):
	raw = run('ffmpeg', '-v', 'error', '-i', v, '-vf', 'scale=16:9', '-fps_mode', 'passthrough', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-')
	f = np.frombuffer(raw, np.uint8).reshape(-1, 9, 16, 3).astype(int); g = (f[..., 1] > 200).all((1, 2)) & (f[..., 0] < 60).all((1, 2)) & (f[..., 2] < 60).all((1, 2))
	t = np.array([float(x.split(',')[0]) for x in run('ffprobe', '-v', 'error', '-select_streams', 'v', '-show_entries', 'packet=pts_time', '-of', 'csv=p=0', v).decode().split()])
	return t, [i for i in np.flatnonzero(g[:len(t)])]
if __name__ == '__main__':
	d = sys.argv[1]; v = max(glob.glob(d + '/raw*.mkv'), key=os.path.getsize); a = max(glob.glob(d + '/raw*dspdump*.wav'), key=os.path.getsize); t, g = greens(v); g = [i for k, i in enumerate(g) if not k or i != g[k - 1] + 1]
	print('pictures', len(t), 'marks at', [round(float(t[i]), 3) for i in g]); g += [len(t)] * int(len(g) % 2 and g[-1] < len(t) - 3)
	for n in range(0, len(g) - 1, 2):
		b, e = float(t[g[n]]) + 1.5 / 60, float(t[g[n + 1] - 1]) + .5 / 60
		run('ffmpeg', '-v', 'error', '-y', '-ss', f'{b:.4f}', '-to', f'{e:.4f}', '-i', v, '-ss', f'{max(0, b + LATE):.4f}', '-to', f'{e + LATE:.4f}', '-i', a, '-map', '0:v', '-map', '1:a', '-r', '60000/1001', '-c:v', 'libx264', '-crf', os.environ.get('CRF', '12'), '-preset', 'veryfast', '-pix_fmt', 'yuv420p', '-c:a', 'pcm_s16le', f'{d}/take{n // 2 + 1}.mkv')
		print(f'take{n // 2 + 1}: {e - b:.2f} s')
