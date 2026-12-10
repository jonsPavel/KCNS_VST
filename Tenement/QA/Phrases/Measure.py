"""Compare JUCE stereo sums before independent gain matching."""
import numpy as np
from pathlib import Path
from scipy.signal import resample_poly
import soundfile as sf

root=Path(__file__).resolve().parents[2]
fs=48000
mix=np.fromfile(root/'QA/channels.f32',dtype='<f4').reshape(4,8*fs,2).astype(float)
assert np.isfinite(mix).all()
def db(x):
    return 20*np.log10(np.maximum(1e-12,x))
def rms(x):
    return np.sqrt(np.mean(x*x))
print('variant,peak4x_dbfs,rms_dbfs,mono_vs_stereo_db,solo1_dbfs,voice_section_dbfs,solo2_dbfs')
for name,x in zip(('dry','static','phrases','guitar_bypass'),mix):
    peak=db(np.max(np.abs(resample_poly(x,4,1,axis=0))))
    row=[peak,db(rms(x)),db(rms(x.mean(axis=1))/rms(x))]
    row.extend(db(rms(x[a*fs:b*fs])) for a,b in [(0,2),(2,6),(6,8)])
    print(name,*[round(n,5) for n in row],sep=',')
assert np.array_equal(mix[1],mix[3])
assert np.max(np.abs(mix[2]-mix[1]))>.001
# A single playback gain keeps the raw differences between variants.
sequence=np.concatenate([mix[1],np.zeros((fs,2)),mix[2]])
sequence*=.80/np.max(np.abs(resample_poly(sequence,4,1,axis=0)))
sf.write(root/'Tenement-0131-AB.wav',sequence,fs,subtype='PCM_24')
