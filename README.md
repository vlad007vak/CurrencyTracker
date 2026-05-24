# FINANCAT - Currency & FX Rate Tracker

I developed this professional desktop application using C++ and the Qt6 framework for real-time currency conversion and historical exchange rate visualization. The application integrates directly with the National Bank of Poland (NBP) REST API.

## Key Features
* **Real-time API Integration:** I implemented asynchronous fetching of live currency exchange rates using `QNetworkAccessManager` to prevent UI freezing.
* **Interactive Data Visualization:** The app displays historical rate trends (Day/Week/Month/Year) using `QtCharts` with smooth data animations.
* **Trend Analysis:** It automatically calculates and displays percentage growth or decline for selected periods.
* **CSV Data Export:** I added functionality that allows users to export historical chart data to a `.csv` file for Excel or further business analysis.
* **Smart UI/UX:** The interface features a one-click currency swap button, intuitive commission adjustment, and a modern, responsive design.
* **Offline Caching:** The application saves fetched rates locally (`rates.json`), ensuring it remains functional even without an active internet connection.

## Tech Stack
* **Language:** C++ (C++20)
* **Framework:** Qt6 (Core, Gui, Widgets, Network, Charts)
* **Build System:** CMake
* **Data Handling:** JSON (Parsing and Serialization), REST API

## Screenshots
<img width="1518" height="639" alt="image" src="https://github.com/user-attachments/assets/c98fcfae-6037-45c0-9546-2969d9a41fd6" />


## How to Build and Run
1. Clone this repository to your local machine.
2. Open the `CMakeLists.txt` file in Qt Creator.
3. Ensure you have the Qt6 components installed (Widgets, Network, Charts).
4. Configure the project using your preferred compiler (e.g., MinGW 64-bit) and run.

## About Me
Hi, I'm **Vladyslav Vakula**. I am a Computer Science student at Koszalin University of Technology with a strong focus on backend development, networking, and software architecture.
