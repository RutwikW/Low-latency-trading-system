cmake_minimum_required(VERSION 3.10)
project(LowLatencyTradingSystem)

set(CMAKE_CXX_STANDARD 17)

# Market Data components
add_executable(market_data_feed market_data/market_data_feed.cpp)
add_executable(market_data_ingestor market_data/market_data_ingestor.cpp)

# Order Execution Engine
add_executable(order_execution execution_engine/order_execution.cpp)

# Python Signal Receiver Bridge
add_executable(signal_receiver bridge/signal_receiver.cpp)

target_include_directories(signal_receiver PRIVATE bridge)