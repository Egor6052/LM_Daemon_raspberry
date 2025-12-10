#include <iomanip>
#include <chrono>
#include <sstream>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <string>
#include <nlohmann/json.hpp>

#include "../headers/main-decl.h"
#include <thread>

using json = nlohmann::json;

std::string getCurrentDateTime() {
    using namespace std::chrono;

    auto now = system_clock::now();
    std::time_t t = system_clock::to_time_t(now);

    std::tm tm{};
    localtime_r(&t, &tm);

    std::ostringstream oss;
    // Формат: Рік-Місяць-День_Години:Хвилини:Секунди
    oss << std::put_time(&tm, "%Y-%m-%d_%H:%M:%S");

    return oss.str();
}

bool ping_host(const std::string& host) {
    // Пінг хосту (можна використати system() або бібліотеку)
    std::string cmd = "ping -c 1 -W 2 " + host + " > /dev/null 2>&1";
    return system(cmd.c_str()) == 0;
}




// std::string station_id = "null";
// std::string timestamp = "undefined";
// std::string temperature = "0";
// std::string latitude = "0";
// std::string longitude = "0";
// std::string humidity = "0";

// --- UART file descriptor ---
// int uart_fd = -1;

// Raspberry Pi 5 UART in GPIO
// /boot/config.txt:
// enable_uart=1
// dtoverlay=uart0

// Щоб відкрити UART без sudo, користувач має бути в групі dialout:
// sudo usermod -a -G dialout $(whoami)

// uart-ttl in USB
// bool usb_uart_init(const char *device) {
//     uart_fd = open(device, O_RDWR | O_NOCTTY | O_NDELAY);
//     if (uart_fd < 0)
//     {
//         std::cerr << "[UART] Failed to open device " << device << std::endl;
//         return false;
//     }
//     fcntl(uart_fd, F_SETFL, 0);
//     termios options{};
//     tcgetattr(uart_fd, &options);
//     cfsetispeed(&options, B9600);
//     cfsetospeed(&options, B9600);
//     options.c_cflag |= (CLOCAL | CREAD);
//     options.c_cflag &= ~PARENB;
//     options.c_cflag &= ~CSTOPB;
//     options.c_cflag &= ~CSIZE;
//     options.c_cflag |= CS8;
//     tcsetattr(uart_fd, TCSANOW, &options);
//     std::cout << "[UART] Initialized on " << device << std::endl;
//     return true;
// }

// Raspberry Pi 5 UART in GPIO

// bool gpio_uart_init(const char *device) {
//     // O_NDELAY (або O_NONBLOCK) важливий, щоб read не зависав!
//     uart_fd = open(device, O_RDWR | O_NOCTTY | O_SYNC | O_NDELAY);
//     if (uart_fd < 0) {
//         std::cerr << "[UART] Failed to open device " << device << std::endl;
//         return false;
//     }

//     // Це робить читання неблокуючим. Якщо даних немає, read поверне -1, а не зависне.
//     fcntl(uart_fd, F_SETFL, FNDELAY); 

//     termios options{};
//     if (tcgetattr(uart_fd, &options) != 0) {
//         std::cerr << "[UART] tcgetattr failed" << std::endl;
//         close(uart_fd);
//         return false;
//     }

//     cfsetispeed(&options, B9600);
//     cfsetospeed(&options, B9600);

//     options.c_cflag |= (CLOCAL | CREAD);
//     options.c_cflag &= ~PARENB;
//     options.c_cflag &= ~CSTOPB;
//     options.c_cflag &= ~CSIZE;
//     options.c_cflag |= CS8;
//     options.c_cflag &= ~CRTSCTS;

//     options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
//     options.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL);
//     options.c_oflag &= ~OPOST;

//     if (tcsetattr(uart_fd, TCSANOW, &options) != 0) {
//         std::cerr << "[UART] tcsetattr failed" << std::endl;
//         close(uart_fd);
//         return false;
//     }

//     // Скидаємо сміття в буфері при старті
//     tcflush(uart_fd, TCIOFLUSH);

//     std::cout << "[UART] Initialized on " << device << " (Non-blocking mode)" << std::endl;
//     return true;
// }

// 2. Відправка запиту
// bool uart_request_update() {
//     if (uart_fd < 0) return false;
//     std::string request = R"({"mk":"1","data":"true"})";
//     int bytes = write(uart_fd, request.c_str(), request.size());
//     if (bytes <= 0) {
//         std::cerr << "[UART] Failed to send request. Closing descriptor to force reconnect." << std::endl;
//         close(uart_fd);
//         uart_fd = -1; // Маркуємо як закритий
//         return false;
//     }
//     std::cout << "[UART] Sent request: " << request << std::endl;
//     return true;
// }

// 3. Читання відповіді
// void update_data_from_uart() {
//     if (uart_fd < 0) {
//         std::cout << "[UART] UART not initialized!" << std::endl;
//         return;
//     }

//     std::string packet = "";
//     char buffer[256];
//     int attempts = 0;
//     const int MAX_ATTEMPTS = 40; // 40 * 50ms = 2 секунди очікування

//     while (attempts < MAX_ATTEMPTS) {
//         ssize_t bytes = read(uart_fd, buffer, sizeof(buffer) - 1);
        
//         if (bytes > 0) {
//             buffer[bytes] = '\0';
//             packet += buffer;
//             if (packet.find('}') != std::string::npos) break; 
//         } else {
//             // Оскільки режим non-blocking, ми потрапимо сюди відразу, якщо даних немає
//             // Чекаємо трохи і пробуємо знову
//             std::this_thread::sleep_for(std::chrono::milliseconds(50));
//         }
//         attempts++;
//     }

//     if (packet.empty()) {
//         std::cout << "[UART] No data received (Timeout)" << std::endl;
//         return; // Просто виходимо, не зависаємо
//     }

//     // Обрізка JSON
//     size_t start = packet.find_first_of('{');
//     size_t end   = packet.find_last_of('}');
    
//     if (start != std::string::npos && end != std::string::npos && end > start) {
//         packet = packet.substr(start, end - start + 1);
//     } else {
//         return;
//     }

//     try {
//         json j = json::parse(packet);
//         if (j.contains("id")) station_id = j["id"].get<std::string>();
//         if (j.contains("lat")) latitude = std::to_string(j.value("lat", 0.0));
//         if (j.contains("lng")) longitude = std::to_string(j.value("lng", 0.0));
//         if (j.contains("temp")) temperature = std::to_string(j.value("temp", 0.0));
//         if (j.contains("hum")) humidity = std::to_string(j.value("hum", 0.0));
        
//         // Оновлюємо timestamp тільки коли прийшли валідні дані
//         timestamp = getCurrentDateTime();

//         std::cout << "[UART] Success: Temp=" << temperature << ", Hum=" << humidity << std::endl;
//     } catch (...) {
//         std::cerr << "[UART] JSON parse error" << std::endl;
//     }
// }

// std::string getStationID() { return station_id; }
// std::string getTimestamp() { return getCurrentDateTime(); }
// std::string getLatitude() { return latitude; }
// std::string getLongitude() { return longitude; }
// std::string getTemperature() { return temperature; }
// std::string getHumidity() { return humidity; }


// bool is_data_valid() {
//     return (
//         // timestamp != "undefined" && timestamp != "" &&
//             latitude != "0" && latitude != "0.0" &&
//             longitude != "0" && longitude != "0.0" &&
//             temperature != "0" && temperature != "0.0" &&
//             humidity != "0" && humidity != "0.0");
// }

