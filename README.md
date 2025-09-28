## Dự án cảm biến màu sắc mã nguồn mở - QAO-CS

Todo: viết phần intro

![alt text](<images/Screenshot 2025-09-28 at 14.43.35.png>)

nói chung là cố làm 1 cái cảm biến màu rẻ, dễ sài, chống nhiễu.

## HDSD



Cảm biến có 6 chân, 2 chân nguồn, VCC, GND, có thể cấp từ 3v3 đến 5v. 
> Lưu ý: nên sử dụng điện áp ổn định để cho ra kết quả lặp lại. 
3 chân RED, GRE, BLUE tương ứng với 3 màu đỏ, xanh lá và xanh dương đọc được, chân SIG là cường độ sáng được xuất dưới dạng xung PPM.

Cảm biến được lập trình có 2 chế độ, mặc định cảm biến sẽ ở chế độ 1, khi cắm jumper ở vị trí MODE, cảm biến khi khởi động sẽ vào chế độ 2.

* Chế độ mặc định (1), xuất tín hiệu ON/OFF dựa theo màu sắc đọc được

* Chế độ xuất xung (2), xuất tín hiệu xung PPM ra cả 3 chân RED, GRE, BLUE.

> xung PPM mặc định được xuất ở 1 kHz, duty cycle (0-100%) tương ứng với cường độ tính hiệu từ >0us? đến <1000us?
<!-- > cái này cần check -->

### Code Arduino mẫu để đọc tín hiệu
#### ĐỌC TÍN HIỆU Ở CHẾ ĐỘ 1 (Mặc Định)
Đọc màu cơ bản: 
``` C++
int inRed = 10;
int inBlue = 9;
int inGreen = 8;

unsigned long long t = 0;
void setup() {
  pinMode(inRed , INPUT);
  pinMode(inBlue , INPUT);
  pinMode(inGreen , INPUT);
  Serial.begin(9600);
}
void loop() {
    Serial.println("--- COLOR ---");
    Serial.print("Red: ");
    Serial.println(digitalRead(inRed));
    Serial.print("Blue: ");
    Serial.println(digitalRead(inBlue));
    Serial.print("Green: ");
    Serial.println(digitalRead(inGreen));
    delay(1000);
}
```

Đọc cường độ tín hiệu
``` C++
int inSignal = 7;
int signal = 0
unsigned long long t = 0;
void setup() {
  pinMode(inSignal , INPUT);
  Serial.begin(9600);
}
void loop() {
  //tín hiệu trả về có thể bị mất (trả về 0), chỉ cập nhập khi có tín hiệu
  int signal_temp = pulseIn(inSignal, HIGH, 1000);
  if(signal_temp) signal = signal_temp;
  if(millis() - t > 100){
    Serial.print("Signal Strength ");
    Serial.println(signal);
    t = millis();
  }
}
```

#### ĐỌC TÍN HIỆU Ở CHẾ ĐỘ 2

``` C++
int inRed = 10;
int inBlue = 9;
int inGreen = 8;
int inSignal = 7;

int r = 0;
int g = 0;
int b = 0;
int e = 0;

unsigned long long t = 0;
void setup() {
  pinMode(inRed , INPUT);
  pinMode(inBlue , INPUT);
  pinMode(inGreen , INPUT);
  pinMode(inSignal , INPUT);
  Serial.begin(9600);
}
void loop() {
  //not guarantee to get the data!
  int tR = pulseIn(inRed, HIGH, 1000); 
  int tB = pulseIn(inBlue, HIGH, 1000);
  int tG = pulseIn(inGreen, HIGH, 1000);
  int tA = pulseIn(inSignal, HIGH, 1000);
  if(tR)r = tR;
  if(tB)g = tB;
  if(tG)b = tG;
  if(tA)e = tA;
  if(millis() - t > 100){
    Serial.print(r);
    Serial.print(" ");
    Serial.print(g);
    Serial.print(" ");
    Serial.print(b);
    Serial.print(" ");
    Serial.println(e);
    t = millis();
  }
}
```
## Phát triển

cứ thoải mái tạo Pull Request nhé

TODO: viết thêm phần này

Cần dùng mạch nạp WCH-LINKE Lưu ý phải có chữ **E** mới nạp được, có thể tham khảo https://dientu360.com/mach-nap-wch-linke-usb2-0-cho-mcu-risc-v
![alt text](<images/Screenshot 2025-09-28 at 15.27.26.png>)
Sử dụng [Mounriver Studio](https://www.mounriver.com) tương thích với Mac, PC.

Sau khi cắm vào máy, cần cài đặt mode trong phần cài đặt download setting.
![alt text](<images/Screenshot 2025-09-28 at 15.22.59.png>)


Sau đó chỉ cần cắm dây như sau
* **3v3 -> VCC**  (V0.1 bị lỗi 3v3 không nối với VCC :)
* GND -> GND
* DIO -> DIO

Là có thể download code mới.