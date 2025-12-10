# AI Image Recognition Service (Firebase + Raspberry Pi)

## Опис проєкту

Система являє собою сервіс, який запускається разом із системою на Raspberry Pi та працює у фоновому режимі.  
Сервіс відслідковує нові запити у Firebase, обробляє їх за допомогою нейронної мережі та повертає результат назад у Firebase.

Користувач взаємодіє із системою через вебсайт, який:
- приймає зображення;
- перетворює його у монохромну теплову карту;
- стискає зображення;
- формує масив значень яскравості від 0 до 1;
- відправляє масив у Firebase;
- отримує відповідь від нейронної мережі через той же Firebase, та відображає її.

Нейронна мережа працює на Raspberry Pi, сайт хоститься на GitHub Pages.  
Проєкт повністю безкоштовний у використанні.

---

## Архітектура системи

Сайт (GitHub Pages)  
→ Firebase (запит)
→ Firebase (відповідь)
→ Сервіс на Raspberry Pi
→ Нейронна мережа на Python  
→ Сайт на GitHub Pages
---

## Функціональні можливості

- Розпізнавання тварин та людей.
- Обробка зображень у вигляді числових масивів.
- Передача запитів та відповідей через Firebase.
- Робота у вигляді системного сервісу.
- Вебінтерфейс для користувача.

---

## Етапи розробки

1. Побудувати та навчити нейронну мережу на відповідному датасеті для прийому вхідних даних у вигляді масиву.
2. Побудувати оточення для нейронної мережі на C++ та реалізувати її як системний сервіс.
3. Розробити вебсайт для прийому зображення та формування масиву.
4. Створити базу даних у Firebase для збереження запитів і відповідей.

---



#### Платформи та технології
``` 
Raspberry Pi (нейронна мережа)
Python (модель ШІ)
C++ (системний сервіс)
Firebase (база даних)
GitHub Pages (хостинг сайту)
JavaScript (обробка зображення)
```



---
## Daemon Management

##### Reload Daemons
```sh
sudo systemctl daemon-reload
```

##### Restart Daemon
```sh
sudo systemctl restart ml_server.service
```

##### Check Daemon Status
```sh
sudo systemctl status ml_server.service
```

##### Disable Daemon
```sh
sudo systemctl disable ml_server.service
```

##### Enable Daemon
```sh
sudo systemctl enable ml_server.service
```

##### Stop Daemon
```sh
sudo systemctl stop ml_server.service
```
##### Start Daemon
```sh
sudo systemctl start ml_server.service
```

##### Delete Daemon
```sh
sudo rm /etc/systemd/system/ml_server.service
```

