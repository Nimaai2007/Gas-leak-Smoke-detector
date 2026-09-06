import argparse, json
from pathlib import Path
import h5py
import numpy as np

ROOT=Path(__file__).resolve().parent

def load_h5(path):
    with h5py.File(path,"r") as f:
        mean=f["scaler_mean"][...]
        scale=f["scaler_scale"][...]
        weights=[]; biases=[]; i=0
        while f"weights/{i}" in f:
            weights.append(f[f"weights/{i}"][...]); biases.append(f[f"biases/{i}"][...]); i+=1
        classes=json.loads(f.attrs["classes"])
    return mean,scale,weights,biases,classes

def relu(x): return np.maximum(0,x)

def predict(x, model_name):
    mean,scale,weights,biases,classes=load_h5(ROOT/model_name/"saved_model.h5")
    z=(x-mean)/scale
    for i,w in enumerate(weights[:-1]): z=relu(z@w+biases[i])
    logits=z@weights[-1]+biases[-1]
    return classes[int(np.argmax(logits))]

ap=argparse.ArgumentParser()
for n in ["mq2","mq6","temperature","humidity","mq2-rate"]: ap.add_argument("--"+n, type=float, required=True)
ap.add_argument("--model", choices=["mlp","dnn"], default="dnn")
a=ap.parse_args()
x=np.array([[a.mq2,a.mq6,a.temperature,a.humidity,a.__dict__["mq2_rate"]]],float)
print(predict(x,a.model))
