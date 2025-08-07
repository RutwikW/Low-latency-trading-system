

import pandas as pd
import numpy as np
import xgboost as xgb
from sklearn.model_selection import train_test_split
from sklearn.metrics import classification_report

# === CONFIGURATION ===
INPUT_FILE = 'price_data.csv'
OUTPUT_FEATURE_FILE = 'features.csv'
MODEL_OUTPUT = 'model.json'
FUTURE_WINDOW = 10  # How many rows ahead to look for price movement
PRICE_THRESHOLD = 0.005  # 0.5% movement = BUY/SELL signal

def label_price_movement(prices, window, threshold):
    labels = []
    for i in range(len(prices)):
        if i + window >= len(prices):
            labels.append(0)  # No label at end of dataset
            continue
        future_price = prices[i + window]
        current_price = prices[i]
        change = (future_price - current_price) / current_price

        if change > threshold:
            labels.append(1)  # BUY
        elif change < -threshold:
            labels.append(-1)  # SELL
        else:
            labels.append(0)  # HOLD
    return labels

def main():
    print(f"Loading {INPUT_FILE}...")
    df = pd.read_csv(INPUT_FILE)
    df = df[['price', 'timestamp']].copy()
    df['price'] = df['price'].astype(float)

    # Sort by time just in case
    df['timestamp'] = pd.to_datetime(df['timestamp'])
    df.sort_values(by='timestamp', inplace=True)

    # Feature engineering
    df['pct_change_1'] = df['price'].pct_change(periods=1)
    df['pct_change_5'] = df['price'].pct_change(periods=5)
    df['ma_5'] = df['price'].rolling(window=5).mean()
    df['ma_10'] = df['price'].rolling(window=10).mean()
    df['momentum'] = df['price'] - df['price'].shift(5)

    # Drop NaNs
    df.dropna(inplace=True)
    df.reset_index(drop=True, inplace=True)

    # Labeling
    df['label'] = label_price_movement(df['price'].values, FUTURE_WINDOW, PRICE_THRESHOLD)
    df['label'] = df['label'].map({-1: 0, 0: 1, 1: 2})
    # Save features for training
    feature_cols = ['pct_change_1', 'pct_change_5', 'ma_5', 'ma_10', 'momentum']
    df[feature_cols + ['label']].to_csv(OUTPUT_FEATURE_FILE, index=False)
    print(f"Saved features to {OUTPUT_FEATURE_FILE}")

    # Train/test split
    X = df[feature_cols]
    y = df['label']
    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, stratify=y, random_state=42)

    # Train XGBoost
    model = xgb.XGBClassifier(objective='multi:softmax', num_class=3)
    model.fit(X_train, y_train)
    y_pred = model.predict(X_test)

    print("\nClassification Report:")
    print(classification_report(y_test, y_pred, digits=4))

    # Save model
    model.save_model(MODEL_OUTPUT)
    print(f"Trained model saved to {MODEL_OUTPUT}")

if __name__ == '__main__':
    main()