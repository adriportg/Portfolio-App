// pantalla_contacto.cpp - Portada: tarjeta de visita con el contacto.
#include "pantallas.h"
#include "dibujo.h"
#include "estado.h"

static const int W = 104, H = 66, R = 8;
static const int ALTURA_OLA = 2, SEPARACION_OLAS = 7;
static const float LAMBDA = 0.35f;

static uint8_t texto[H][W];
static uint8_t frente[H][W];
static uint8_t dorso[H][W];
static bool caras_listas = false;

static const float D = 170; // distancia a la tarjeta

static bool dentroTarjeta(int lx, int ly) {
  if (lx < 0 || ly < 0 || lx >= W || ly >= H) return false;   // fuera del rectángulo
  int cx = constrain(lx, R, W - 1 - R);
  int cy = constrain(ly, R, H - 1 - R);
  int dx = lx - cx, dy = ly - cy;
  return dx * dx + dy * dy <= R * R;
}

static bool esBorde(int lx, int ly) { // será borde si alguno de sus 4 vecinos está fuera de la tarjeta
  if (!dentroTarjeta(lx, ly)) return false;        
  return !dentroTarjeta(lx - 1, ly) ||             // izquierda fuera
         !dentroTarjeta(lx + 1, ly) ||             // derecha fuera
         !dentroTarjeta(lx, ly - 1) ||             // arriba fuera
         !dentroTarjeta(lx, ly + 1);               // abajo fuera
}

static bool patron(int lx, int ly) {
  int fase = lroundf(ALTURA_OLA * sinf(lx * LAMBDA));
  return (ly + fase) % SEPARACION_OLAS == 0;
}

static void textoFrente(int x, int y) {
  u8g2.setFont(u8g2_font_6x10_tf);
  const char* portfolio = "PORTFOLIO";
  int tx = x + (W - (int)u8g2.getUTF8Width(portfolio)) / 2;
  u8g2.drawUTF8(tx, y + 15, portfolio);
  
  int cx = x + W / 2, cy = y + 20;
  u8g2.drawTriangle(cx - 3, cy, cx + 3, cy, cx, cy - 3);
  u8g2.drawTriangle(cx - 3, cy, cx + 3, cy, cx, cy + 3);

  u8g2.drawHLine(x + 18, cy, (cx - 5) - (x + 18));
  u8g2.drawHLine(cx + 5, y + 20, (x + W - 18) - (cx + 5));

  u8g2.setFont(u8g2_font_helvB08_tf); //Otros fondos: ncenB10_tf
  const char* nombre = "ADRIÁN";
  int nx = x + (W - (int)u8g2.getUTF8Width(nombre)) / 2;

  const char* apellidos = "PULIDO ORTEGA";
  int ax = x + (W - (int)u8g2.getUTF8Width(apellidos)) / 2;

  u8g2.drawUTF8(nx, y + 40, nombre);
  u8g2.drawUTF8(ax, y + 55, apellidos);
}

static void textoDorso(int x, int y) {
  u8g2.setFont(u8g2_font_6x10_tf);
  const char* contacto = "CONTACTO";
  int tx = x + (W - (int)u8g2.getUTF8Width(contacto)) / 2;
  u8g2.drawUTF8(tx, y + 10, contacto);
  u8g2.drawHLine(x + 10, y + 15, 84);

  // Icono LinkedIn 12x12 px
  static const uint8_t logo_linkedin[] = {
    0xFE, 0x07, // Fila  0: .##########.
    0x01, 0x08, // Fila  1: #..........#
    0x09, 0x08, // Fila  2: #..#.......#
    0x01, 0x08, // Fila  3: #..........#
    0xE9, 0x09, // Fila  4: #..#.####..#
    0x29, 0x09, // Fila  5: #..#.#..#..#
    0x29, 0x09, // Fila  6: #..#.#..#..#
    0x29, 0x09, // Fila  7: #..#.#..#..#
    0x29, 0x09, // Fila  8: #..#.#..#..#
    0x01, 0x08, // Fila  9: #..........#
    0x01, 0x08, // Fila 10: #..........#
    0xFE, 0x07  // Fila 11: .##########.
  };
  u8g2.drawXBMP(x + 5, y + 20, 12, 12, logo_linkedin);

  u8g2.setFont(u8g2_font_squeezed_r7_tr);
  u8g2.drawUTF8(x + 20, y + 30, "adrianpulidoortega");

  // Icono correo electronico 12x12 px
  static const uint8_t logo_mail[] = {
    0x00, 0x00, // Fila  0: ............
    0x00, 0x00, // Fila  1: ............
    0xFE, 0x07, // Fila  2: .##########.
    0x02, 0x04, // Fila  3: .#........#.
    0x06, 0x06, // Fila  4: .##......##.
    0x0A, 0x05, // Fila  5: .#.#....#.#.
    0x92, 0x04, // Fila  6: .#..#..#..#.
    0x62, 0x04, // Fila  7: .#...##...#.
    0x02, 0x04, // Fila  8: .#........#.
    0xFE, 0x07, // Fila  9: .##########.
    0x00, 0x00, // Fila 10: ............
    0x00, 0x00  // Fila 11: ............
  };
  u8g2.drawXBMP(x + 5, y + 35, 12, 12, logo_mail);

  u8g2.setFont(u8g2_font_squeezed_r7_tr);

  u8g2.drawUTF8(x + 20, y + 41, "adrianpulido.ortega");
  u8g2.drawUTF8(x + 20, y + 48, "@gmail.com");

  // Icono GitHub 12x12 px
  static const uint8_t logo_github[] = {
    0x04, 0x01, // Fila  0: ..#.....#...
    0x0C, 0x03, // Fila  1: ..##....##..
    0xFC, 0x03, // Fila  2: ..########..
    0xFE, 0x07, // Fila  3: .##########.
    0xFE, 0x07, // Fila  4: .##########.
    0xFE, 0x07, // Fila  5: .##########.
    0xFE, 0x07, // Fila  6: .##########.
    0xFC, 0x03, // Fila  7: ..########..
    0xF9, 0x01, // Fila  8: #..######...
    0x66, 0x00, // Fila  9: .##..##.....
    0xF4, 0x00, // Fila 10: ..#.####....
    0xF8, 0x01  // Fila 11: ...######...
  };
  u8g2.drawXBMP(x + 5, y + 48, 12, 12, logo_github);

  u8g2.setFont(u8g2_font_squeezed_r7_tr);
  u8g2.drawUTF8(x + 20, y + 58, "adriportg");
}

static void capturarTexto(void (*dibujarTexto)(int, int)) {
  u8g2.clearBuffer();
  dibujarTexto(0, 0);
  uint8_t* buf = u8g2.getBufferPtr();
  for (int ly = 0; ly < H; ly++)
    for (int lx = 0; lx < W; lx++)
      texto[ly][lx] = (buf[(ly >> 3) * 128 + lx] >> (ly & 7)) & 1;
  u8g2.clearBuffer();
}

static bool cercaDeTexto(int lx, int ly, int M) {
  for (int dy = -M; dy <= M; dy++)
    for (int dx = -M; dx <= M; dx++)
      if (dentroTarjeta(lx + dx, ly + dy) && texto[ly + dy][lx + dx]) return true;
  return false;
}

static void componer(uint8_t cara[H][W], bool invertido) {
  for (int ly = 0; ly < H; ly++) {
    for (int lx = 0; lx < W; lx++) {
      if (!dentroTarjeta(lx, ly)) cara[ly][lx] = 0;
      else if (esBorde(lx, ly)) cara[ly][lx] = 1;
      else {
        bool zonaLisa = invertido && ly > 17;   // dorso: sin patrón bajo la línea del título
        bool v = texto[ly][lx] || (!zonaLisa && !cercaDeTexto(lx, ly, 2) && patron(lx, ly));
        if (invertido) v = !v;
        cara[ly][lx] = v;
      }
    }
  }
}

void contactoGiro(int pasos) {
  // fase E: empujar el giro de la tarjeta
}

static void pintar(uint8_t cara[H][W], int x, int y) {
  for (int ly = 0; ly < H; ly++)
    for (int lx = 0; lx < W; lx++)
      if (cara[ly][lx]) u8g2.drawPixel(x + lx, y + ly);
}

void pantallaContacto(const Estado& e, uint32_t ahora) {
  if (!caras_listas) {
    capturarTexto(textoFrente);  
    componer(frente, false);
    capturarTexto(textoDorso);   
    componer(dorso, true);

    caras_listas = true;
  }
  
  // Ciclos de "pausa + media vuelta": la tarjeta se queda quieta mostrando una cara
  // y luego gira 180 grados hasta la otra.
  const uint32_t PAUSA = 3000, GIRO = 800;        // ms
  const uint32_t CICLO = PAUSA + GIRO;
  uint32_t n = ahora / CICLO;                     // medias vueltas completadas
  uint32_t t = ahora % CICLO;                     // punto dentro del ciclo actual

  float ang = n * PI;                             // quieta: n medias vueltas exactas
  if (t >= PAUSA) {
    float p = (t - PAUSA) / (float)GIRO;          // progreso del giro, de 0 a 1
    p = p * p * (3 - 2 * p);                      // smoothstep: arranca y frena suave
    ang += p * PI;
  }
  float c = cosf(ang);
  float s = sinf(ang);
  bool deFrente = (c >= 0);
  uint8_t (*cara)[W] = deFrente ? frente : dorso;   // qué array leer

  for (int sx = 0; sx < 128; sx++) {
    float k = sx - 64;
    float den = D*c - k*s;

    if (fabsf(den) < 0.001) continue;
    float x = k * D / den;

    if (x < -W / 2 || x >= W / 2) continue;
    float z = x * s; //profundidad del punto
    float esc = D / (D + z); //escala, >1 cerca / <1 lejos

    float h = (H / 2) * esc;
    int u = (int)(x + W / 2);
    int col = deFrente ? u : W - 1 - u; //dorso en espejo

    for (int sy = (int)(64 - h); sy <= (int)(64 + h); sy++) {
      int v = (int)((sy - 64) / h * (H / 2) + H / 2); // fila de la tarjeta
      if (v >= 0 && v < H && cara[v][col]) u8g2.drawPixel(sx, sy);
    }
  }
}


