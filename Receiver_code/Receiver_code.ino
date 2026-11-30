
#include <TroykaIMU.h> // Библиотека для работы с модулями IMU

#include <SoftwareSerial.h>

#define BT_RX 5  // На ESP8266 подключается к TXD на HC-06
#define BT_TX 4  // На ESP8266 подключается к RXD на HC-06

SoftwareSerial BluetoothSerial(BT_RX, BT_TX);

#include <nRF24L01.h>
/*
  Подключаем библиотеку  для работы с nRF24L01+
*/
#include <RF24.h>

#include <async.h> // Библиотека для асинхронной работы для датчика наклона


Async asyncEngine = Async();
/*
  Создаём объект radio для работы с библиотекой RF24,
  указывая номера выводов модуля (CE, SS).
*/
RF24 radio(9, 10);


float receivedData[3];

uint8_t pipe;

Madgwick filter;
// Создаём объект для работы с гироскопом
Gyroscope gyroscope;
// Создаём объект для работы с акселерометром
Accelerometer accelerometer;

float gx, gy, gz, ax, ay, az;
// Переменные для хранения самолётных углов ориентации
float yaw, pitch, roll;
// Переменная для хранения частоты выборок фильтра
float sampleRate = 100;


float angles[6];

void setup() {
  Serial.begin(115200);
  BluetoothSerial.begin(9600);
   gyroscope.begin(); // Инициализируем гироскоп
  accelerometer.begin(); // Инициализируем 
  filter.begin(); // Устанавливаем калибровочные данные


  radio.begin();
  /*
    Указываем канал передачи данных (от 0 до 125)
    (один приёмник может принимать данные от нескольких передатчиков — до 6 труб).
    Выбираем канал в котором нет шумов!
  */
  radio.setChannel(112);
  radio.setDataRate(RF24_2MBPS);
  radio.setPALevel(RF24_PA_MIN);
  radio.openReadingPipe(1, 0x0123456789LL);
  radio.startListening();


}

void loop() {
  asyncEngine.run(); // Запуск асинхронной функции
  short id = asyncEngine.setInterval(calculations, 10);



  // Вычисляем частоту обработки фильтра через 

if (radio.available(&pipe)) {
    /*
      Читаем данные из буфера в массив receivedData указывая
      сколько всего байт может поместиться в массив.
    */
    radio.read(&receivedData, sizeof(receivedData));
    /*
      Если данные пришли от 1 передатчика (по 1 трубе),
      то можно выполнить соответствующее действие ...
    */
    for (int i = 3; i < 6; i++) {
      // Serial.print(receivedData[i]);
      // Serial.print(' ');
      angles[i] = receivedData[i-3];
      
    }
  }
  
  // Serial.print("Данные [ ");
    for (int i = 0; i < 6; i++) {
      BluetoothSerial.print(angles[i]);
      BluetoothSerial.print(";");
      
      
      
    }
    BluetoothSerial.println();
}


void calculations() {
  unsigned long startMillis = millis(); // Запоминаем время
 // Считываем данные с акселерометра в единицах G
 accelerometer.readAccelerationGXYZ(ax, ay, az);

 // Считываем данные с гироскопа в радианах в секунду
 gyroscope.readRotationRadXYZ(gx, gy, gz);

 filter.setFrequency(sampleRate);  // Устанавливаем частоту фильтра
 // Обновляем входные данные в фильтр

 filter.update(gx, gy, gz, ax, ay, az);
 // Получаем из фильтра углы: yaw, pitch и roll
 yaw = filter.getYawDeg(); // Коорлината Z
 pitch = filter.getPitchDeg(); //  Координата Y
 roll = filter.getRollDeg(); // Координата X


//  Serial.print("Z: ");
//  Serial.print(yaw);
//  Serial.print("\t\t");
//  Serial.print("Y: ");
//  Serial.print(pitch);
//  Serial.print("\t\t");
//  Serial.print("X: ");
//  Serial.println(roll);

 angles[0] = roll;
 angles[1] = pitch;
 angles[2] = yaw;

  unsigned long deltaMillis = millis() - startMillis; // время измерения


  sampleRate = 1000 / deltaMillis;


}
