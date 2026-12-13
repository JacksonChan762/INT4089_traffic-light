// A 路三燈控制。先上載一次，看看哪一盞燈亮起。
void setup() {
  pinMode(2, OUTPUT);  // 紅燈
  pinMode(3, OUTPUT);  // 黃燈
  pinMode(4, OUTPUT);  // 綠燈

  // 只改以下三行的 HIGH 或 LOW，再按 Upload。
  // HIGH 亮，LOW 熄。試試只讓綠燈亮起。
  digitalWrite(2, HIGH);
  digitalWrite(3, LOW);
  digitalWrite(4, LOW);
}

void loop() {
  // 保持上面設定的燈號。
}
