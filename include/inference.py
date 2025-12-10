import sys
import json
import numpy as np
import tensorflow as tf
import base64
import os # Додаємо для потенційного використання

# Шлях до вашої навченої моделі H5.
# Припустимо, що скрипт запускається з кореня проєкту, і модель знаходиться у "include".
MODEL_PATH = '../include/cifar_3class_cnn_model.h5' 
CLASS_NAMES = ['Automobile', 'Deer', 'Dog']

# Глобальна змінна для моделі, щоб уникнути постійного завантаження (імітація демона)
NN_MODEL = None

def load_model():
    """Завантажує модель TensorFlow/Keras."""
    global NN_MODEL
    
    # 💡 Покращення: Використовуйте абсолютний шлях до моделі, щоб уникнути помилок
    # шлях відносно кореня LM_Raspberry/
    base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    absolute_model_path = os.path.join(base_dir, "include", "cifar_3class_cnn_model.h5")
    
    if NN_MODEL is None:
        try:
            print("INFO: Loading model...", file=sys.stderr)
            # Використовуйте 'compile=False' для швидшого завантаження
            NN_MODEL = tf.keras.models.load_model(absolute_model_path, compile=False)
            print("INFO: Model loaded successfully.", file=sys.stderr)
        except Exception as e:
            # Важливо: виводимо помилки у stderr, щоб stdout залишився чистим
            print(f"ERROR: Failed to load model from {absolute_model_path}. {e}", file=sys.stderr)
            sys.exit(1)
    return NN_MODEL

def run_prediction(model, image_data):
    """Виконує передбачення."""
    try:
        # 1. Форматування вхідного масиву
        # image_data вже має бути списком чисел після розкодування JSON
        input_array = np.array(image_data, dtype=np.float32)
        
        # Перевірка розміру (32*32*3 = 3072 елементи)
        if input_array.size != 3072:
            print(f"ERROR: Invalid image size ({input_array.size} elements, expected 3072)", file=sys.stderr)
            return "Error: Invalid image size (expected 3072 elements)"

        # Зміна форми: (3072,) -> (1, 32, 32, 3)
        input_tensor = input_array.reshape(1, 32, 32, 3)

        # 2. Запуск інференції
        predictions = model.predict(input_tensor, verbose=0)
        
        # 3. Вибір класу
        predicted_index = np.argmax(predictions[0])
        predicted_class = CLASS_NAMES[predicted_index]
        
        # 4. Повернення результату
        return predicted_class

    except Exception as e:
        print(f"ERROR during inference: {e}", file=sys.stderr)
        return "Error: Inference failed"

if __name__ == "__main__":
    
    # 1. Завантажуємо модель
    model = load_model()
    
    # 2. Читаємо весь вхід, який тепер є чистим Base64-рядком
    try:
        # Читаємо чистий Base64-рядок, переданий через pipe
        base64_data_in = sys.stdin.read().strip()
        
        if not base64_data_in:
            print("Error: Empty data received from C++.", file=sys.stderr)
            # Якщо пустий, не виходимо з помилкою 1, а повертаємо Error
            print("Error: Empty data") 
            sys.exit(0) 
        
        # 3. Декодування Base64 у JSON-рядок
        # Base64 декодується у байти
        decoded_bytes = base64.b64decode(base64_data_in) 
        
        # Перетворюємо байти на рядок JSON (який має містити масив float)
        json_array_string = decoded_bytes.decode('utf-8') 
        
        # 4. Парсинг JSON-масиву
        # Очікуємо, що це буде масив чисел, наприклад: [0.9, 0.9, ...]
        image_array = json.loads(json_array_string)

        if image_array:
            result = run_prediction(model, image_array)
            # Виводимо РЕЗУЛЬТАТ (ТІЛЬКИ РЕЗУЛЬТАТ) у stdout
            print(result)
        else:
            print("Error: Decoded array is empty or invalid.", file=sys.stderr)
            print("Error: Decoded array is empty")

    except base64.binascii.Error:
        print("Error: Failed to decode Base64 data.", file=sys.stderr)
        print("Error: Base64 decode failed")
    except json.JSONDecodeError:
        print("Error: Failed to parse JSON array from decoded Base64.", file=sys.stderr)
        # ⚠️ Це ваша попередня помилка. Тепер вона означає, що Base64 не містив коректного JSON.
        print("Error: JSON parse failed") 
    except Exception as e:
        print(f"Error in main execution: {e}", file=sys.stderr)
        print(f"Error: Internal runtime error: {e}")