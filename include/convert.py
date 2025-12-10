import tensorflow as tf

# Завантаження збереженої моделі Keras
model = tf.keras.models.load_model('cifar_3class_cnn_model.h5')

# Конвертація у формат TFLite
converter = tf.lite.TFLiteConverter.from_keras_model(model)
tflite_model = converter.convert()

# Збереження TFLite моделі
with open('cifar_3class_cnn_model.tflite', 'wb') as f:
    f.write(tflite_model)
print("Модель успішно конвертовано у cifar_3class_cnn_model.tflite")