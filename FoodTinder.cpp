#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <thread>
#include <random>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

struct Dish {
    string name;
    string ingredients;
    string image;
};

// Раскодировка строк из браузера
string UrlDecode(const string& value) {
    string result;

    for (size_t i = 0; i < value.length(); ++i) {
        if (value[i] == '+') {
            result += ' ';
        }
        else if (value[i] == '%' && i + 2 < value.length()) {
            string hex = value.substr(i + 1, 2);
            char ch = static_cast<char>(strtol(hex.c_str(), nullptr, 16));
            result += ch;
            i += 2;
        }
        else
            result += value[i];
    }

    return result;
}

// Возвращает список всех блюд из файла
vector<Dish> LoadDishes(const string& filename) {
    vector<Dish> dishes;

    ifstream file(filename);
    if (file.is_open() == false) {
        ofstream create(filename);
        create.close();
        file.open(filename);
    }
    if (file.is_open() == false)
        return dishes;

    string line;

    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        Dish d;
        getline(ss, d.name, '|');
        getline(ss, d.ingredients, '|');
        getline(ss, d.image, '|');
        if (d.name.empty() == false) {
            dishes.push_back(d);
        }
    }

    return dishes;
}

// Защита от изменения вёрстки
string EscapeHtml(const string& str) {
    string result;

    for (char c : str) {
        switch (c) {
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '"': result += "&quot;"; break;
        case '&': result += "&amp;"; break;
        default: result += c;
        }
    }

    return result;
}

// Генерирация html кода страницы меню
string GenerateMenuHtml(const vector<Dish>& dishes) {
    stringstream html;
    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><title>Меню</title>"
        << "<link rel='stylesheet' href='/style.css'>"
        << "<link href='https://fonts.googleapis.com/css2?family=Lobster&family=Open+Sans:wght@400;700&display=swap' rel='stylesheet'>"
        << "</head><body>"
        << "<div class='page-container'>"
        << "<a href='/' class='close-btn' title='Закрыть'>✕</a>"
        << "<h1 class='page-title'>МЕНЮ</h1>"
        << "<div class='menu-grid'>";

    for (const auto& dish : dishes) {
        string imgSrc = dish.image.empty() ?
            "https://via.placeholder.com/300x200?text=No+Image" :
            EscapeHtml(dish.image);

        html << "<div class='menu-card'>"
            << "<div class='menu-card-image'>"
            << "<img src='" << imgSrc << "' alt='" << EscapeHtml(dish.name) << "' onerror=\"this.src='https://via.placeholder.com/300x200?text=No+Image'\">"
            << "</div>"
            << "<div class='menu-card-title'>" << EscapeHtml(dish.name) << "</div>"
            << "</div>";
    }

    if (dishes.empty()) {
        html << "<p style='text-align:center; grid-column: 1/-1; color: #888;'>Пока нет блюд. Добавьте первое!</p>";
    }

    html << "</div></div></body></html>";
    return html.str();
}

// Генерирация html кода страницы рандомного выбора (тиндер)
string GenerateChoiceHtml() {
    stringstream html;

    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><title>Выбор</title>"
        << "<link rel='stylesheet' href='/style.css'>"
        << "<link href='https://fonts.googleapis.com/css2?family=Lobster&family=Open+Sans:wght@400;700&display=swap' rel='stylesheet'>"
        << "</head><body>"
        << "<div class='tinder-container' id='tinderContainer'>"
        << "<a href='/' class='close-btn' title='Закрыть'>✕</a>"
        << "<div class='tinder-card' id='tinderCard'>"
        << "<div class='tinder-card-image'><img id='cardImage' src='' alt=''></div>"
        << "<div class='tinder-card-info'>"
        << "<h2 id='cardName'></h2>"
        << "<p id='cardIngredients'></p>"
        << "</div>"
        << "</div>"
        << "<div class='tinder-buttons'>"
        << "<button class='tinder-btn skip-btn' onclick='swipeLeft()'>✕</button>"
        << "<button class='tinder-btn like-btn' onclick='swipeRight()'>♥</button>"
        << "</div>"
        << "</div>"
        << "<div class='match-popup' id='matchPopup' style='display:none;'>"
        << "<a href='/' class='close-btn' title='Закрыть'>✕</a>"
        << "<div class='match-content'>"
        << "<h2>Это взаимный лайк!</h2>"
        << "<img id='matchImage' src='' alt=''>"
        << "<p class='match-text'>Приятного аппетита!</p>"
        << "</div>"
        << "</div>"
        << "<script>"
        << "let dishes = [];"
        << "let currentIndex = 0;"
        << "let usedIndices = [];"
        << "let shownCount = 0;"
        << "function shuffleArray(arr) {"
        << "  for (let i = arr.length - 1; i > 0; i--) {"
        << "    const j = Math.floor(Math.random() * (i + 1));"
        << "    [arr[i], arr[j]] = [arr[j], arr[i]];"
        << "  }"
        << "}"
        << "function loadDishes() {"
        << "  fetch('/api/dishes')"
        << "    .then(r => r.json())"
        << "    .then(data => {"
        << "      dishes = data;"
        << "      shuffleArray(dishes);"
        << "      if (dishes.length > 0) {"
        << "        showDish(0);"
        << "      } else {"
        << "        document.getElementById('tinderCard').innerHTML = '<div style=\"text-align:center; padding:50px;\"><h2>Нет блюд</h2><p>Добавьте блюда через кнопку \"Добавить\"</p></div>';"
        << "      }"
        << "    });"
        << "}"
        << "function showDish(index) {"
        << "  if (index >= dishes.length) {"
        << "    shuffleArray(dishes);"
        << "    index = 0;"
        << "  }"
        << "  currentIndex = index;"
        << "  const dish = dishes[index];"
        << "  document.getElementById('cardImage').src = dish.image || 'https://via.placeholder.com/400x300?text=No+Image';"
        << "  document.getElementById('cardName').textContent = dish.name;"
        << "  document.getElementById('cardIngredients').textContent = dish.ingredients;"
        << "  const card = document.getElementById('tinderCard');"
        << "  card.classList.remove('swipe-left', 'swipe-right');"
        << "  card.style.opacity = '1';"
        << "  card.style.transform = 'translateX(0) rotate(0deg)';"
        << "}"
        << "function swipeLeft() {"
        << "  const card = document.getElementById('tinderCard');"
        << "  card.classList.add('swipe-left');"
        << "  setTimeout(() => { showDish(currentIndex + 1); }, 300);"
        << "}"
        << "function swipeRight() {"
        << "  const card = document.getElementById('tinderCard');"
        << "  card.classList.add('swipe-right');"
        << "  setTimeout(() => {"
        << "    document.getElementById('matchImage').src = dishes[currentIndex].image || 'https://via.placeholder.com/400x300?text=No+Image';"
        << "    document.getElementById('matchPopup').style.display = 'flex';"
        << "    document.getElementById('tinderContainer').style.display = 'none';"
        << "  }, 300);"
        << "}"
        << "loadDishes();"
        << "</script>"
        << "</body></html>";

    return html.str();
}

// Генерирация html кода страницы добавления блюд
string GenerateAddHtml() {
    stringstream html;

    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><title>Добавить блюдо</title>"
        << "<link rel='stylesheet' href='/style.css'>"
        << "<link href='https://fonts.googleapis.com/css2?family=Lobster&family=Open+Sans:wght@400;700&display=swap' rel='stylesheet'>"
        << "</head><body>"
        << "<div class='page-container'>"
        << "<a href='/' class='close-btn' title='Закрыть'>✕</a>"
        << "<h1 class='page-title'>ДОБАВИТЬ БЛЮДО</h1>"
        << "<div class='add-cards'>"
        << "<div class='add-card'>"
        << "<div class='add-card-header'>Название</div>"
        << "<input type='text' id='nameInput' class='add-input' placeholder='Введите название блюда'>"
        << "</div>"
        << "<div class='add-card'>"
        << "<div class='add-card-header'>Ингредиенты</div>"
        << "<input type='text' id='ingredientsInput' class='add-input' placeholder='Введите ингредиенты'>"
        << "</div>"
        << "<div class='add-card'>"
        << "<div class='add-card-header'>Фото</div>"
        << "<input type='text' id='imageInput' class='add-input' placeholder='Ссылка на фото'>"
        << "</div>"
        << "</div>"
        << "<button id='addButton' class='add-submit-btn' disabled onclick='addDish()' title='Сначала необходимо заполнить все поля'>ДОБАВИТЬ</button>"
        << "</div>"
        << "<div class='success-popup' id='successPopup' style='display:none;'>"
        << "<div class='success-content'>"
        << "<h2>✓</h2>"
        << "<p>Успешно добавлено!</p>"
        << "</div>"
        << "</div>"
        << "<script>"
        << "const nameInput = document.getElementById('nameInput');"
        << "const ingredientsInput = document.getElementById('ingredientsInput');"
        << "const imageInput = document.getElementById('imageInput');"
        << "const addButton = document.getElementById('addButton');"
        << "function checkInputs() {" /*проверка на заполненость полей*/
        << "  addButton.disabled = !(nameInput.value.trim() && ingredientsInput.value.trim() && imageInput.value.trim());"
        << "}"
        << "nameInput.addEventListener('input', checkInputs);"
        << "ingredientsInput.addEventListener('input', checkInputs);"
        << "imageInput.addEventListener('input', checkInputs);"
        << "function addDish() {"
        << "  fetch('/api/add', {"
        << "    method: 'POST',"
        << "    headers: {'Content-Type': 'application/x-www-form-urlencoded'},"
        << "    body: 'name=' + encodeURIComponent(nameInput.value.trim()) + '&ingredients=' + encodeURIComponent(ingredientsInput.value.trim()) + '&image=' + encodeURIComponent(imageInput.value.trim())"
        << "  }).then(r => {"
        << "    if (r.ok) {"
        << "      const popup = document.getElementById('successPopup');"
        << "      popup.style.display = 'flex';"
        << "      setTimeout(() => { window.location.href = '/'; }, 1500);"
        << "    }"
        << "  });"
        << "}"
        << "</script>"
        << "</body></html>";

    return html.str();
}

// Генерирация html кода главной страницы
string GenerateIndexHtml() {
    stringstream html;

    html << "<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><title>Кулинарная книга</title>"
        << "<link rel='stylesheet' href='/style.css'>"
        << "<link href='https://fonts.googleapis.com/css2?family=Lobster&family=Open+Sans:wght@400;700&display=swap' rel='stylesheet'>"
        << "</head><body>"
        << "<div class='kitchen-bg'></div>"
        << "<div class='main-overlay'>"
        << "<div class='button-group'>"
        << "<a href='/menu' class='main-btn menu-btn'>МЕНЮ</a>"
        << "<a href='/choice' class='main-btn choice-btn'>ВЫБОР</a>"
        << "<a href='/add' class='main-btn add-dish-btn'>ДОБАВИТЬ</a>"
        << "</div>"
        << "</div>"
        << "</body></html>";

    return html.str();
}

// Список блюд в json 
string GenerateDishesJson(const vector<Dish>& dishes) {
    stringstream json;
    json << "[";

    for (size_t i = 0; i < dishes.size(); i++) {
        if (i > 0) json << ",";
        json << "{\"name\":\"" << EscapeHtml(dishes[i].name) << "\","
            << "\"ingredients\":\"" << EscapeHtml(dishes[i].ingredients) << "\","
            << "\"image\":\"" << EscapeHtml(dishes[i].image) << "\"}";
    }

    json << "]";
    return json.str();
}

// Извлечение значения из POST запроса
string GetFormField(const string& body, const string& name) {
    string key = name + "=";
    size_t start = body.find(key);
    if (start == string::npos) return "";
    start += key.length();
    size_t end = body.find("&", start);
    string value = body.substr(start, (end == string::npos ? body.size() : end) - start);
    return UrlDecode(value);
}

// Обработка http запросов
void HandleRequest(SOCKET clientSocket, const string& request) {
    istringstream requestStream(request);
    string method, path;
    requestStream >> method >> path;

    if (method == "GET") {
        string content, contentType = "text/html";

        if (path == "/" || path == "/index.html") {
            content = GenerateIndexHtml();
        }
        else if (path == "/menu") {
            vector<Dish> dishes = LoadDishes("dishes.txt");
            content = GenerateMenuHtml(dishes);
        }
        else if (path == "/choice") {
            content = GenerateChoiceHtml();
        }
        else if (path == "/add") {
            content = GenerateAddHtml();
        }
        else if (path == "/style.css") {
            contentType = "text/css";
            ifstream file("style.css");

            if (file.is_open()) {
                content.assign(istreambuf_iterator<char>(file), {});
            }
        }
        else if (path == "/api/dishes") {
            contentType = "application/json";
            vector<Dish> dishes = LoadDishes("dishes.txt");
            content = GenerateDishesJson(dishes);
        }
        else
            content = "error 404";

        ostringstream response;
        response << "HTTP/1.1 200 OK\r\nContent-Type: " << contentType << "; charset=UTF-8\r\n\r\n" << content;

        send(clientSocket, response.str().c_str(), response.str().length(), 0);
    }
    else if (method == "POST" && path == "/api/add") {
        size_t position = request.find("\r\n\r\n");

        if (position != string::npos) {
            string body = request.substr(position + 4);

            string name = GetFormField(body, "name");
            string ingredients = GetFormField(body, "ingredients");
            string image = GetFormField(body, "image");

            // Убираем разделители
            auto clean = [](string& s) {
                replace(s.begin(), s.end(), '|', ' ');
                replace(s.begin(), s.end(), '\n', ' ');
                replace(s.begin(), s.end(), '\r', ' ');
                };
            clean(name);
            clean(ingredients);
            clean(image);

            ofstream out("dishes.txt", ios::app);
            if (out.is_open()) {
                out << name << "|" << ingredients << "|" << image << "\n";
                out.close();
                cout << "Saved: " << name << " | " << ingredients << " | " << image << endl;
                cout << "File location: dishes.txt" << endl;
            }
            else
                cout << "ERROR: Не получается открыть dishes.txt!" << endl;

            string response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=UTF-8\r\n\r\nOK";
            send(clientSocket, response.c_str(), response.length(), 0);
        }
    }
    else {
        string response = "HTTP/1.1 405 Метод не определён \r\n\r\n";
        send(clientSocket, response.c_str(), response.length(), 0);
    }
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, SOMAXCONN);

    cout << "Сервер работает на http://localhost:8080\n";
    cout << "Нажмите Ctrl+C для остановки\n";

    // Создаём пустой файл dishes.txt если его нет
    ifstream test("dishes.txt");
    if (!test.is_open()) {
        ofstream create("dishes.txt");
        create.close();
    }
    test.close();

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        string request; // Http запрос
        char buffer[4096];
        int bytes;

        do {
            bytes = recv(client, buffer, sizeof(buffer), 0);

            if (bytes > 0) {
                request.append(buffer, bytes);

                if (request.find("\r\n\r\n") != string::npos) {
                    size_t header_end = request.find("\r\n\r\n") + 4;
                    size_t content_length_pos = request.find("Content-Length:");

                    if (content_length_pos != string::npos) {
                        size_t len_start = content_length_pos + 15;

                        while (len_start < request.size() && isspace(request[len_start]))
                            ++len_start;

                        size_t len_end = request.find("\r\n", len_start);
                        int content_length = stoi(request.substr(len_start, len_end - len_start));

                        while (request.size() - header_end < static_cast<size_t>(content_length)) {
                            bytes = recv(client, buffer, sizeof(buffer), 0);

                            if (bytes > 0)
                                request.append(buffer, bytes);
                            else 
                                break;
                        }
                    }

                    break;
                }
            }
        } while (bytes > 0);

        if (!request.empty()) {
            HandleRequest(client, request);
        }
        this_thread::sleep_for(chrono::milliseconds(1));
        closesocket(client);
    }

    return 0;
}