
#include <iostream>
#include <stdexcept>
#include <cstdio>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "../headers/firebase.h"

using json = nlohmann::json;

const std::string PYTHON_BASE_DIR = "/home/admin/Programs/LM_Raspberry/"; 

const std::string VENV_ACTIVATE_SCRIPT = PYTHON_BASE_DIR + "venv/bin/activate"; 

const std::string PYTHON_SCRIPT_PATH = PYTHON_BASE_DIR + "include/inference.py";

std::string sendToLM(const std::string& image_data_base64) {
    
    // 1. ПІДГОТОВКА: Використовуємо Base64-рядок як чистий текст
    // БЕЗ JSON-ОБГОРТКИ та БЕЗ СКЛАДНОГО ЕКРАНУВАННЯ
    std::string safe_payload = image_data_base64;
    
    // ⚠️ ВИПРАВЛЕННЯ: Екрануємо лише одинарні лапки, якщо вони є у Base64-рядку
    // Цей рядок може бути дуже довгим, тому будь-яка спеціальна обробка,
    // крім заміни одинарних лапок, може бути небезпечною.
    size_t pos = safe_payload.find('\'');
    while (pos != std::string::npos) {
        // Заміна ' на '\'' (Це закриває лапку, вставляє екрановану лапку, відкриває лапку)
        safe_payload.replace(pos, 1, "'\\''"); 
        pos = safe_payload.find('\'', pos + 4); 
    }
    
    // 2. Створення команди: Передаємо чистий Base64-рядок у Python
    // Python тепер повинен прийняти Base64 та *розкодувати* його в JSON.
    std::string command = 
        "sh -c \". " + VENV_ACTIVATE_SCRIPT + " && printf '%s' '" + safe_payload + 
        "' | python " + PYTHON_SCRIPT_PATH + "\"";
        
    std::string result = "";
    
    std::cout << ANSI_YELLOW << "[NN Bridge DEBUG] Running command: " << command << ANSI_RESET << std::endl;
    
    // 3. Запуск Python-скрипта та читання stdout (використання popen)
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        std::cerr << ANSI_RED << "[NN Bridge CRITICAL] popen() failed!" << ANSI_RESET << std::endl;
        return "Error: C++ Bridge failed";
    }

    char buffer[128];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }

    // 4. Закриття процесу та перевірка коду виходу
    int exit_code = pclose(pipe);
    // ... (решта логіки pclose та обробки результату залишається без змін)
    if (WIFEXITED(exit_code) && WEXITSTATUS(exit_code) != 0) {
        std::cerr << ANSI_RED << "[NN Bridge ERROR] Python script exited with non-zero status: " << WEXITSTATUS(exit_code) << ANSI_RESET << std::endl;
        return "Error: Python Exit Code";
    }

    // 5. Очищення та повернення результату
    result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    result.erase(std::remove(result.begin(), result.end(), '\r'), result.end());
    
    if (result.empty() || result.rfind("Error:", 0) == 0) {
        std::cerr << ANSI_RED << "[NN Bridge ERROR] Python returned: " << (result.empty() ? "EMPTY RESPONSE" : result) << ANSI_RESET << std::endl;
        return "Error: Empty/Invalid Prediction";
    }

    std::cout << ANSI_GREEN << "[NN Bridge] Prediction Result: " << result << ANSI_RESET << std::endl;
    return result;
}