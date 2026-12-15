\# Çoklu Thread ile G/Ç İşlem Kuyruğu Simülatörü



İşletim Sistemleri dersi kapsamında geliştirilen bu proje, bir işletim sistemindeki

disk okuma/yazma taleplerini çoklu thread yapısıyla simüle eder.



\## Özellikler

\- Her G/Ç isteği ayrı bir thread olarak temsil edilir (en az 8 istek)

\- İstekler ortak bir kuyrukta tutulur ve önceliklerine göre işlenir

\- Ortak kuyruğa erişim Mutex ile korunur

\- Her isteğin bekleme ve tamamlanma süresi ekrana yazdırılır



\## Derleme ve Çalıştırma

&#x20;   gcc -pthread src/\*.c -o simulator

&#x20;   ./simulator



\## Proje Yapısı

\- `src/io\_request.h` – veri yapıları ve fonksiyon tanımları

\- `src/queue.c` – öncelikli kuyruk ve Mutex işlemleri

\- `src/client.c` – istek oluşturan thread'ler

\- `src/worker.c` – istekleri işleyen thread ve süre hesapları

\- `src/main.c` – programın giriş noktası



\## Geliştiriciler

\- Mustafa Deniz Çam

\- Burak Nizam

