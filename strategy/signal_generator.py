

import socket
import json
import time

# Server details - must match your C++ receiver
HOST = '127.0.0.1'
PORT = 9100  # Choose a different port from the market data feed

def send_trade_signal(side, symbol, quantity):
    signal = {
        "side": side,
        "symbol": symbol,
        "quantity": quantity
    }
    message = json.dumps(signal).encode('utf-8')

    try:
        with socket.create_connection((HOST, PORT)) as sock:
            sock.sendall(message)
            print(f"Sent signal: {signal}")
    except ConnectionRefusedError:
        print("Could not connect to the execution engine. Make sure it's running.")

if __name__ == "__main__":
    print("Python strategy is running...")

    # Manual testing mode: send a signal every few seconds
    while True:
        input("Press Enter to send a test BUY AAPL 100 signal...")
        send_trade_signal("BUY", "AAPL", 100)
        time.sleep(1)