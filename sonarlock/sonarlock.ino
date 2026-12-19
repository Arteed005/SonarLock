// SonarLock - sonar sesi + 6 LED + hedef kilitleme + HTML ayar paneli
// Pinler: Trig 7, Echo 8, Servo 9, Buzzer 10
// LED'ler: Yesil 2-3, Sari 4-5, Kirmizi 6-11
// Bilgisayardan gelen komutlar (her biri satir sonuyla biter):
//   0 / 1   : sistemi kapat / ac
//   A<n>    : adim (derece)          ornek: A2
//   B<n>    : bekleme (ms)           ornek: B40
//   M<n>    : menzil (cm)            ornek: M40
//   T<n>    : tepki suresi (ms)      ornek: T300
//   K<0/1>  : hedef kilitleme kapali/acik
//   S<n>    : en uzun kilit suresi (ms)  ornek: S5000

#include <Servo.h>

const int TRIG_PIN = 7;
const int ECHO_PIN = 8;
const int SERVO_PIN = 9;
const int BUZZER_PIN = 10;

// Sirasiyla: Yesil1, Yesil2, Sari1, Sari2, Kirmizi1, Kirmizi2
const int LEDLER[6] = {2, 3, 4, 5, 6, 11};

const int MIN_ACI = 15;
const int MAX_ACI = 165;
const int ONAY_FARK_CM = 15;        // iki olcum bu kadar yakinsa cisim "gercek" sayilir
// Iki ping arasinda en az bu kadar sure olmali. Daha sik ping atilirsa onceki
// pingin odada seken gec yankisi yeni cisim sanilir (hayalet).
const unsigned long PING_ARASI_MS = 50;

// Kilit davranisi
const int KACIRMA_LIMIT = 4;        // ust uste bu kadar olcum kacarsa hedef gitti sayilir
const int TAKIP_FARK_CM = 40;       // olcum hedefin son mesafesine bu kadar yakinsa "ayni hedef"
const unsigned long SOGUMA_MS = 3000;  // kilit suresi dolunca ayni bolgeye bu sure tekrar kilitlenmez
const int SOGUMA_ACI = 20;          // "ayni bolge" sayilan aci farki

// Ayarlar: HTML panelinden degistirilir. Bunlar acilistaki varsayilanlar.
int adim = 1;                       // her olcumde kac derece donsun
int bekleMs = 40;                   // her adimda bekleme
int menzilCm = 40;                  // LED ve buzzer bu mesafeden itibaren tepki verir
unsigned long tutMs = 300;          // cizgi cismi gectikten sonra tepki bu kadar surer
bool kilitAcik = true;              // hedef kilitleme acik mi
unsigned long kilitSureMs = 5000;   // en fazla bu kadar kilitli kalir

// LED esikleri menzile gore otomatik hesaplanir.
// Menzil 40 cm iken: sari 40 ve 30 cm, kirmizi 15 ve 8 cm.
int sari1()    { return menzilCm; }
int sari2()    { return menzilCm * 3 / 4; }
int kirmizi1() { return menzilCm * 3 / 8; }
int kirmizi2() { return menzilCm / 5; }

char komut[16];
byte komutUzunluk = 0;

Servo radarServo;
int anlikDeger = -1;            // cizginin su an gordugu mesafe (-1 = yok)
unsigned long anlikZaman = 0;
unsigned long sonPing = 0;
bool aktif = true;
int aci = MIN_ACI;
int yon = 1;

// Kilit durumu
bool kilitli = false;
int kilitAci = 90;
unsigned long kilitBaslangic = 0;
int sonKilitAci = -100;
unsigned long sonKilitBitis = 0;
int hedefD = -1;                // hedefin en son olculen mesafesi
int kacirma = 0;                // ust uste kacan olcum sayisi
unsigned long sonOlcumZamani = 0;

int mesafeOlc() {
  // Onceki pingin yankilari sonsun diye gerekirse bekle
  unsigned long gecen = millis() - sonOlcumZamani;
  if (gecen < PING_ARASI_MS) delay(PING_ARASI_MS - gecen);

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long sure = pulseIn(ECHO_PIN, HIGH, 12000);  // ~2 m'ye kadar bekle
  sonOlcumZamani = millis();
  if (sure == 0) return -1;
  return sure * 0.0343 / 2;
}

// Hayalet onleyici: bir cisim gorurse kisa bir sure sonra tekrar olcer.
// Iki olcum birbirini tutmazsa (eski yanki, parazit) yok sayar.
int guvenliOlc() {
  int d1 = mesafeOlc();
  if (d1 < 0) return -1;
  int d2 = mesafeOlc();          // PING_ARASI_MS kadar bekleyip tekrar olcer
  if (d2 < 0 || abs(d1 - d2) > ONAY_FARK_CM) return -1;
  return (d1 + d2) / 2;
}

// Servoyu aciya getirip olcer
int olcAci(int a) {
  radarServo.write(a);
  delay(bekleMs);
  return guvenliOlc();
}

bool menzilde(int d) {
  return d > 0 && d <= menzilCm;
}

// Anlik mod: sadece cizginin o an gordugune tepki verir.
// Cizgi cismi gecince tutMs sonra normale doner.
int anlikYakin(int d) {
  unsigned long simdi = millis();
  if (menzilde(d)) {
    anlikDeger = d;
    anlikZaman = simdi;
  } else if (simdi - anlikZaman > tutMs) {
    anlikDeger = -1;
  }
  return anlikDeger;
}

// Kac LED yanacagini ayarlar (0-6). Soldan saga dolar: yesil -> sari -> kirmizi
void ledleriYak(int adet) {
  for (int i = 0; i < 6; i++) digitalWrite(LEDLER[i], i < adet ? HIGH : LOW);
}

void ledGosterge(int yakin) {
  if (yakin < 0 || yakin > sari1()) ledleriYak(2);  // bos: sadece yesiller
  else if (yakin > sari2())        ledleriYak(3);  // + 1 sari
  else if (yakin > kirmizi1())     ledleriYak(4);  // + 2 sari
  else if (yakin > kirmizi2())     ledleriYak(5);  // + 1 kirmizi
  else                             ledleriYak(6);  // hepsi
}

void sonar(int yakin) {
  unsigned long aralik;
  int frekans;
  if (yakin < 0) {               // hicbir sey yok: sakin ping
    aralik = 2000;
    frekans = 800;
  } else {                       // yaklastikca siklasir ve incelir
    int d = constrain(yakin, 5, menzilCm);
    aralik = map(d, 5, menzilCm, 80, 1200);
    frekans = map(d, 5, menzilCm, 2000, 900);
  }
  if (millis() - sonPing >= aralik) {
    tone(BUZZER_PIN, frekans, 60);
    sonPing = millis();
  }
}

// Olcumu ekrana gonderir, ses ve LED'leri gunceller
void raporla(int a, int d) {
  Serial.print(a);
  Serial.print(',');
  Serial.println(d);
  int yakin = anlikYakin(d);
  sonar(yakin);
  ledGosterge(yakin);
}

void durumGonder() {
  Serial.print("DURUM,");
  Serial.println(aktif ? 1 : 0);
}

void ayarGonder() {
  Serial.print("AYAR,");
  Serial.print(adim);        Serial.print(',');
  Serial.print(bekleMs);     Serial.print(',');
  Serial.print(menzilCm);    Serial.print(',');
  Serial.print(tutMs);       Serial.print(',');
  Serial.print(kilitAcik ? 1 : 0); Serial.print(',');
  Serial.println(kilitSureMs);
}

// ---------- Hedef kilitleme ----------
void kilitle(int a, int d) {
  hedefD = d;
  kilitli = true;
  kilitAci = a;
  kacirma = 0;
  kilitBaslangic = millis();
  Serial.print("KILIT,1,");
  Serial.println(a);
}

// sureDoldu = true ise ayni bolgeye bir sure tekrar kilitlenmez (masa, duvar gibi
// sabit cisimlere sonsuza kadar takilmasin diye). Hedef kaybolduysa bekleme yok.
void kilidiBirak(bool sureDoldu) {
  if (!kilitli) return;
  kilitli = false;
  if (sureDoldu) {
    sonKilitAci = kilitAci;
    sonKilitBitis = millis();
  }
  aci = kilitAci;                // taramaya kaldigi yerden devam et
  anlikDeger = -1;
  Serial.println("KILIT,0");
}

// Hedefin son mesafesine yakin mi? (hayaletleri ve alakasiz cisimleri eler)
bool hedefeBenziyor(int d) {
  return menzilde(d) && (hedefD < 0 || abs(d - hedefD) <= TAKIP_FARK_CM);
}

// Kilitliyken: kafa hedefe bakip TAMAMEN SABIT durur, saga sola bakmaz.
// Hedef ust uste birkac olcumde gorunmezse kilit birakilir ve normal
// tarama hemen devam eder. Hedef hareket ettiyse tarama onu yeniden bulup
// tekrar kilitlenir. (Tek ucuz sensorle en guvenilir yontem bu.)
void kilitDongusu() {
  radarServo.write(kilitAci);
  int d = mesafeOlc();           // kafa hic oynamadigi icin servo bekletmeye gerek yok

  if (hedefeBenziyor(d)) {
    kacirma = 0;
    hedefD = d;
  } else {
    kacirma++;
  }

  // Kisa kacirmalarda ekranda/LED'de hedef kaybolmasin
  raporla(kilitAci, kacirma == 0 ? d : hedefD);

  if (kacirma >= KACIRMA_LIMIT) {
    kilidiBirak(false);          // hedef gitti: hemen taramaya don
  } else if (millis() - kilitBaslangic > kilitSureMs) {
    kilidiBirak(true);           // sure doldu: bu bolgeye bir sure kilitlenme
  }
}

bool kilitlenebilir(int a) {
  if (!kilitAcik) return false;
  bool yakinZamanda = millis() - sonKilitBitis < SOGUMA_MS;
  bool ayniBolge = abs(a - sonKilitAci) < SOGUMA_ACI;
  return !(yakinZamanda && ayniBolge);
}

// ---------- Normal tarama ----------
void taramaDongusu() {
  int d = olcAci(aci);
  raporla(aci, d);

  if (menzilde(d) && kilitlenebilir(aci)) {
    kilitle(aci, d);
    return;
  }

  aci += yon * adim;
  if (aci >= MAX_ACI) { aci = MAX_ACI; yon = -1; }
  if (aci <= MIN_ACI) { aci = MIN_ACI; yon = 1; }
}

// ---------- Komutlar ----------
void sistemiKapat() {
  aktif = false;
  kilidiBirak(false);
  noTone(BUZZER_PIN);
  ledleriYak(0);
  radarServo.write(90);          // kapaninca ortaya park et
  anlikDeger = -1;
}

void komutIsle(const char* k) {
  if (strcmp(k, "1") == 0) {
    aktif = true;
    durumGonder();
    return;
  }
  if (strcmp(k, "0") == 0) {
    sistemiKapat();
    durumGonder();
    return;
  }
  long deger = atol(k + 1);
  switch (k[0]) {
    case 'A': adim = constrain(deger, 1, 10); break;
    case 'B': bekleMs = constrain(deger, 10, 300); break;
    case 'M': menzilCm = constrain(deger, 10, 200); break;
    case 'T': tutMs = constrain(deger, 0, 3000); break;
    case 'K': kilitAcik = (deger == 1); if (!kilitAcik) kilidiBirak(false); break;
    case 'S': kilitSureMs = constrain(deger, 1000, 30000); break;
    case '?': break;
    default: return;             // tanimsiz komut
  }
  ayarGonder();
}

// Gelen karakterleri satir sonuna kadar biriktirip komut olarak isler
void komutKontrol() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (komutUzunluk > 0) {
        komut[komutUzunluk] = 0;
        komutIsle(komut);
        komutUzunluk = 0;
      }
    } else if (komutUzunluk < sizeof(komut) - 1) {
      komut[komutUzunluk++] = c;
    }
  }
}

// Acilista LED'leri sirayla yakip sondurur: kablolari kontrol etmek icin
void ledTesti() {
  for (int i = 0; i < 6; i++) {
    digitalWrite(LEDLER[i], HIGH);
    delay(150);
  }
  delay(300);
  ledleriYak(0);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  for (int i = 0; i < 6; i++) pinMode(LEDLER[i], OUTPUT);
  radarServo.attach(SERVO_PIN);
  ledTesti();
  durumGonder();
}

void loop() {
  komutKontrol();
  if (!aktif) {
    delay(20);
    return;
  }
  if (kilitli) kilitDongusu();
  else taramaDongusu();
}
