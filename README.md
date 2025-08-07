

# Low-Latency Trading System

This project is a simulation of a low-latency algorithmic trading system. It showcases key components used in real-world high-frequency trading setups like market data ingestion, signal generation using XGBoost, and order execution with minimal latency.

---

## 🏗️ Architecture Overview

```
+-------------------+        +-------------------------+        +----------------------+
| Market Data Feed  | ---->  | XGBoost Signal Generator | ---->  | Order Execution Engine |
+-------------------+        +-------------------------+        +----------------------+
```

---

## 📁 Project Structure

- `market_data_feed.cpp`: Simulates a real-time price feed and publishes to port `9000`.
- `market_data_ingestor.cpp`: Receives data from the feed (port 9000) and prepares it for processing.
- `strategy/preprocess_for_xgboost.py`: Extracts technical features and trains the model on historical price data.
- `strategy/xgboost_signal_generator.py`: Loads the trained model and generates BUY/SELL/HOLD signals in real-time.
- `order_execution.cpp`: Receives trading signals from the strategy module (port 9001) and simulates order execution.

---

## ⚙️ How to Build

1. Clone the repository:
```bash
git clone https://github.com/yourusername/low_latency_trading_system.git
cd low_latency_trading_system
```

2. Build the C++ modules using CMake:
```bash
mkdir build
cd build
cmake ..
make
```

---

## ▶️ How to Run

Open three terminals and execute:

### Terminal 1 – Market Data Feed
```bash
./build/market_data_feed
```

### Terminal 2 – Order Execution Engine
```bash
./build/order_execution
```

### Terminal 3 – XGBoost Signal Generator
```bash
/opt/anaconda3/bin/python3 strategy/xgboost_signal_generator.py
```

⚠️ Make sure the model is trained before running the signal generator.

---

## 🧠 Training the XGBoost Model

Run this to generate training data and train the model:

```bash
/opt/anaconda3/bin/python3 strategy/preprocess_for_xgboost.py
```

This will save:
- `features.csv`: Engineered features from `price_data.csv`
- `model.json`: Trained XGBoost model

---

## 📦 Dependencies

Make sure the following Python packages are installed:

```bash
pip install pandas numpy xgboost scikit-learn
```

Also ensure `telnet` is available for simulating client connections.

---

## 📊 Features Used for Modeling

The following features are used in training and inference:

- 1-period and 5-period percent change in price
- 5-period and 10-period moving average
- Momentum over 5 time steps

---

## ✅ Sample Output

You’ll see logs like:

```
Received line: AAPL,109.884,2025-08-07T06:16:59.245Z
Extracted features: ...
HOLD signal for price 109.88
...
```

If a BUY or SELL signal is generated, it will be passed to the order execution engine.

---

## 🚀 Future Enhancements

- Add more advanced ML models or LSTM
- Connect to real-time data from IEX or Alpaca
- Risk management, position sizing, and PnL tracking
- Docker containerization for deployment

---

## 👤 Author

Rutwik Wagh  
Email: rutwikwagh18@gmail.com  
LinkedIn: [linkedin.com/in/rutwikwagh](https://linkedin.com/in/rutwikwagh)

---