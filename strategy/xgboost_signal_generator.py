import pandas as pd
import numpy as np
import xgboost as xgb
from collections import deque
import sys
import socket

# === CONFIGURATION ===
MODEL_PATH = './model.json'
WINDOW = 10  # Number of prices to store

# === LOAD MODEL ===
model = xgb.XGBClassifier()
model.load_model(MODEL_PATH)

# === HELPER: Feature extraction ===
def extract_features(prices):
    prices = pd.Series(prices)
    features = {
        'pct_change_1': prices.pct_change(periods=1).iloc[-1],
        'pct_change_5': prices.pct_change(periods=5).iloc[-1],
        'ma_5': prices.rolling(window=5).mean().iloc[-1],
        'ma_10': prices.rolling(window=10).mean().iloc[-1],
        'momentum': prices.iloc[-1] - prices.shift(5).iloc[-1]
    }
    return pd.DataFrame([features])

# === MAPPING ===
signal_map = {0: 'SELL', 1: 'HOLD', 2: 'BUY'}

# === MAIN LOOP ===
price_buffer = deque(maxlen=WINDOW)

print("XGBoost Signal Generator running...")

# === SETUP SOCKET TO SEND SIGNALS TO ORDER EXECUTION ENGINE ===
ORDER_EXECUTION_HOST = 'localhost'
ORDER_EXECUTION_PORT = 9001
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    sock.connect((ORDER_EXECUTION_HOST, ORDER_EXECUTION_PORT))
    print("Connected to Order Execution Engine.")
except ConnectionRefusedError:
    print("Could not connect to Order Execution Engine on port 9001")
    sys.exit(1)

# === SETUP SOCKET TO RECEIVE MARKET DATA ===
MARKET_DATA_HOST = 'localhost'
MARKET_DATA_PORT = 9000
market_data_sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    market_data_sock.connect((MARKET_DATA_HOST, MARKET_DATA_PORT))
    print("Connected to Market Data Feed.")
    market_data_file = market_data_sock.makefile('r')  # Make it line-readable
except ConnectionRefusedError:
    print("Could not connect to Market Data Feed on port 9000")
    sys.exit(1)

for line in market_data_file:
    try:
        # Expecting line format like: AAPL,100.12,2025-08-07T05:22:17.123Z
        parts = line.strip().split(',')
        if len(parts) < 2:
            continue
        price = float(parts[1])
        print("Received line:", line)
        price_buffer.append(price)

        if len(price_buffer) < WINDOW:
            continue  # Wait until we have enough data

        features = extract_features(list(price_buffer))
        print("Extracted features:", features)
        prediction = model.predict(features)[0]
        print(f"{signal_map[prediction]} signal for price {price:.2f}")
        # Send the signal to order execution engine
        symbol = parts[0]
        signal = signal_map[prediction]
        quantity = 100  # Default trade size for now
        message = f"{signal},{symbol},{quantity}\n"
        sock.sendall(message.encode('utf-8'))
    except Exception as e:
        print("Error:", e)

market_data_sock.close()
sock.close()
