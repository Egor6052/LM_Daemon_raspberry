#include <iostream>
#include <string>
#include <vector>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include "../headers/firebase.h"

using json = nlohmann::json;

std::string ANSI_RESET = "\u001B[0m";
std::string ANSI_BLACK = "\u001B[30m";
std::string ANSI_RED = "\u001B[31m";
std::string ANSI_YELLOW = "\u001B[33m";
std::string ANSI_BLUE = "\u001B[34m";
std::string ANSI_WHITE = "\u001B[37m";
std::string ANSI_GREEN = "\u001B[32m";


const std::string FIREBASE_BASE_URL = 
    "https://lm-raspberry-default-rtdb.europe-west1.firebasedatabase.app/";

const std::string FIREBASE_AUTH_SECRET = "AIzaSyCRdClUX6g8HeDCOKVuO7Pblb21RGd8n_4";


size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

bool connect_to_firebase() {
    curl_global_init(CURL_GLOBAL_ALL);
    return true;
}

void update_task_status(const std::string& firebase_id, const std::string& status) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    std::string update_url = 
        FIREBASE_BASE_URL + "image_tasks/" + firebase_id + ".json?auth=" + FIREBASE_AUTH_SECRET;
        
    json j;
    j["status"] = status;

    std::string json_data = j.dump();

    curl = curl_easy_init();
    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, update_url.c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PATCH"); 
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data.c_str());

        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

        res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if (res == CURLE_OK) {
            std::cout << ANSI_YELLOW << "Task " << firebase_id << " status set to '" << status << "'." << ANSI_RESET << std::endl;
        } else {
            std::cerr << ANSI_RED << "ERROR! Status update failed: " << curl_easy_strerror(res) << ANSI_RESET << std::endl;
        }
    }
}

std::string getBase64Data(const std::string& firebase_id) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if (!curl) return "";

    std::string data_url = 
        FIREBASE_BASE_URL + "image_data/" + firebase_id + "/data.json?auth=" + FIREBASE_AUTH_SECRET;

    curl_easy_setopt(curl, CURLOPT_URL, data_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        std::cerr << ANSI_RED << "ERROR! Image data GET failed: " << curl_easy_strerror(res) << ANSI_RESET << std::endl;
        return "";
    }
    
    try {
        json j = json::parse(readBuffer);
        if (j.is_string()) {
            return j.get<std::string>();
        } else if (j.is_null()) {
             std::cerr << ANSI_RED << "ERROR! Base64 data not found in /image_data/ for ID: " << firebase_id << ANSI_RESET << std::endl;
        }
    } catch (const json::parse_error& e) {
        std::cerr << ANSI_RED << "ERROR! Failed to parse Base64 response: " << e.what() << ANSI_RESET << std::endl;
    }
    return "";
}


// Функція для пошуку нових завдань та отримання даних
bool getNewDataFromDB(TaskRequest& task) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    curl = curl_easy_init();
    if (!curl) {
        std::cerr << ANSI_RED << "[CURL ERROR] Failed to initialize curl." << ANSI_RESET << std::endl;
        return false;
    }

    // 1. Формування URL-запиту: Пошук легких завдань у /image_tasks
    std::string query_url = 
        FIREBASE_BASE_URL + "image_tasks.json?auth=" + FIREBASE_AUTH_SECRET + 
        "&orderBy=\"status\"" + 
        "&equalTo=\"pending\"" + 
        "&limitToFirst=1";

    curl_easy_setopt(curl, CURLOPT_URL, query_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);

    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        std::cerr << ANSI_RED << "ERROR! GET failed: " << curl_easy_strerror(res) << ANSI_RESET << std::endl;
        return false;
    }

    try {
        json j = json::parse(readBuffer);
        
        std::cout << ANSI_YELLOW << "[Firebase DEBUG] Raw JSON received (" << readBuffer.size() << " bytes): " 
                  << (readBuffer.size() > 200 ? readBuffer.substr(0, 200) + "..." : readBuffer) << ANSI_RESET << std::endl;
        
        // ... (Перевірки на помилки) ...
        if (j.contains("error")) {
            std::cerr << ANSI_RED << "[Firebase ERROR] Server returned: " 
                      << j["error"].get<std::string>() << ANSI_RESET << std::endl;
            return false;
        }

        if (j.is_null() || j.empty()) {
            std::cout << ANSI_BLUE << "[Firebase] No new pending tasks found." << ANSI_RESET << std::endl;
            return false;
        }
        
        if (!j.is_object()) {
            std::cerr << ANSI_RED << "[Firebase ERROR] Unexpected JSON format: not an object." << ANSI_RESET << std::endl;
            return false;
        }

        // Беремо перший (і єдиний) ключ і його вміст
        std::string task_id = j.begin().key();
        json task_data = j.begin().value();

        task.firebase_id = task_id;
        task.timestamp = task_data.contains("date") ? task_data["date"].get<std::string>() : "N/A";
        
        std::cout << ANSI_GREEN << "[Firebase INFO] Found pending task: " << task_id << ANSI_RESET << std::endl;
        
        // 2. Виклик другого запиту для отримання Base64-даних (ОДИН РАЗ!)
        std::string base64_data = getBase64Data(task_id);
        
        std::cout << "[DEBUG] Base64 Data Size: " << base64_data.size() << std::endl;

        if (!base64_data.empty()) {
            
            task.image_data_base64 = base64_data;
            std::cout << "[DEBUG] Updating status to processing." << std::endl;
            
            update_task_status(task_id, "processing");

            std::cout << "[DEBUG] Status updated. Returning true." << std::endl;
            return true;
        } else {
            std::cerr << ANSI_RED << "ERROR! Task " << task_id 
                    << " failed to retrieve Base64 data from /image_data/." << ANSI_RESET << std::endl;
        }
        
    } catch (const json::parse_error& e) {
        std::cerr << ANSI_RED << "ERROR! Failed to parse Firebase response: " << e.what() << ". Response was: " 
                  << readBuffer.substr(0, 100) << "..." << ANSI_RESET << std::endl;
    } catch (const std::exception& e) {
        std::cerr << ANSI_RED << "ERROR! Data processing failed: " << e.what() << ANSI_RESET << std::endl;
    }

    return false;
}

// Функція для відправки відповіді (можливо, потребує оновлення URL)
void sendAnswerToDB(const std::string& firebase_id, const std::string& answer) {
    CURL* curl;
    CURLcode res;
    std::string readBuffer;

    std::string update_url = FIREBASE_BASE_URL + "image_tasks/" + firebase_id + ".json?auth=" + FIREBASE_AUTH_SECRET;

    json j;
    j["status"] = "completed";
    j["answer"] = answer;

    std::string json_data = j.dump();

    curl = curl_easy_init();
    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, update_url.c_str());
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "PATCH"); 
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_data.c_str());

        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        
        res = curl_easy_perform(curl);
        
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        
        if (res == CURLE_OK) {
            std::cout << ANSI_GREEN << "Task " << firebase_id << " COMPLETED. Result: " << answer << ANSI_RESET << std::endl;
        } else {
            std::cerr << ANSI_RED << "ERROR! Final answer failed: " << curl_easy_strerror(res) << ANSI_RESET << std::endl;
        }
    }
}