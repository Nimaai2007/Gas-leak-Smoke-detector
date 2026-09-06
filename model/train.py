from pathlib import Path
import json
import h5py
import numpy as np
import pandas as pd
from sklearn.model_selection import train_test_split
from sklearn.neural_network import MLPClassifier
from sklearn.preprocessing import StandardScaler

ROOT = Path(__file__).resolve().parent
DATA = ROOT / "dataset" / "sample_sensor_data.csv"
RESULTS = ROOT.parent / "results"
RESULTS.mkdir(exist_ok=True)

def save_h5(path, model, scaler):
    with h5py.File(path, "w") as f:
        f.attrs["format"] = "scikit-learn-weight-export"
        f.attrs["note"] = "Not a TensorFlow/Keras SavedModel. Rebuild with the same topology for embedded deployment."
        f.create_dataset("scaler_mean", data=scaler.mean_)
        f.create_dataset("scaler_scale", data=scaler.scale_)
        for idx, (w, b) in enumerate(zip(model.coefs_, model.intercepts_)):
            f.create_dataset(f"weights/{idx}", data=w)
            f.create_dataset(f"biases/{idx}", data=b)
        f.attrs["classes"] = json.dumps(model.classes_.tolist())

# Five features defined by the project methodology.
df = pd.read_csv(DATA)
X = df[["mq2", "mq6", "temperature_c", "humidity_pct", "mq2_rate"]].to_numpy(float)
y, classes = pd.factorize(df["label"], sort=True)

X_train, X_test, y_train, y_test = train_test_split(
    X, y, test_size=0.2, random_state=42, stratify=y
)
scaler = StandardScaler().fit(X_train)
Xtr = scaler.transform(X_train)

models = {
    "mlp": MLPClassifier(hidden_layer_sizes=(6,4), activation="relu", solver="adam",
                         max_iter=500, random_state=42),
    "dnn": MLPClassifier(hidden_layer_sizes=(16,12,8), activation="relu", solver="adam",
                         max_iter=500, random_state=42),
}

for name, model in models.items():
    model.fit(Xtr, y_train)
    out = ROOT / name
    out.mkdir(exist_ok=True)
    save_h5(out / "saved_model.h5", model, scaler)
    np.savez(out / "model_meta.npz", classes=classes, hidden_layers=model.hidden_layer_sizes)
    with open(out / "model_summary.json", "w") as f:
        json.dump({"name": name, "hidden_layers": list(model.hidden_layer_sizes), "classes": classes.tolist()}, f, indent=2)

pd.DataFrame({"feature": ["mq2","mq6","temperature_c","humidity_pct","mq2_rate"]}).to_csv(RESULTS/"feature_definition.csv", index=False)
print("Training complete. Demo artifacts written to model/mlp and model/dnn.")
