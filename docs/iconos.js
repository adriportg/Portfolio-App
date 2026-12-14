// Estilo de iconos XBM para dibujar en canvas

const ICONOS = {
  linkedin: [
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
    ],
  email:   [ 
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
   ],
  github:   [ 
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
   ],
};

function dibujarXBM(canvas, bytes, ancho, alto) {
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = '#6ff';
  const bytesPorFila = Math.ceil(ancho / 8);
  for (let y = 0; y < alto; y++) {
    for (let x = 0; x < ancho; x++) {
      const byte = bytes[Math.floor(x / 8) + y * bytesPorFila];
      const encendido = (byte >> (x % 8)) & 1;
      if (encendido) ctx.fillRect(x, y, 1, 1);
    }
  }
}

document.querySelectorAll('.placa canvas').forEach((c) => {
  dibujarXBM(c, ICONOS[c.dataset.icono], 12, 12);
});