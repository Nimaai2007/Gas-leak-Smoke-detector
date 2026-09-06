from pathlib import Path
import json
import h5py
import numpy as np
import pandas as pd
from sklearn.metrics import accuracy_score, precision_recall_fscore_support, confusion_matrix
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler
from sklearn.neural_network import MLPClassifier

ROOT = Path(__file__).resolve().parent
RESULTS = ROOT.parent / "results"
RESULTS.mkdir(exist_ok=True)
df = pd.read_csv(ROOT/"dataset"/"sample_sensor_data.csv")
X = df[["mq2","mq6","temperature_c","humidity_pct","mq2_rate"]].to_numpy(float)
y, classes = pd.factorize(df["label"], sort=True)
Xtr, Xte, ytr, yte = train_test_split(X, y, test_size=0.2, random_state=42, stratify=y)
scaler = StandardScaler().fit(Xtr)
Xtr = scaler.transform(Xtr); Xte = scaler.transform(Xte)

rows=[]
for name, layers in [("MLP",(6,4)), ("DNN",(16,12,8))]:
    model=MLPClassifier(hidden_layer_sizes=layers, activation="relu", solver="adam", max_iter=500, random_state=42)
    model.fit(Xtr,ytr)
    pred=model.predict(Xte)
    p,r,f,_=precision_recall_fscore_support(yte,pred,average="weighted",zero_division=0)
    rows.append({"model":name,"accuracy":accuracy_score(yte,pred),"precision":p,"recall":r,"f1":f})
    cm=confusion_matrix(yte,pred)
    np.savetxt(RESULTS/(name.lower()+"_confusion_matrix.csv"), cm, fmt="%d", delimiter=",")

pd.DataFrame(rows).to_csv(RESULTS/"metrics.csv",index=False)
print(pd.DataFrame(rows).to_string(index=False))
print("\nThese results are from the synthetic demonstration dataset.")
