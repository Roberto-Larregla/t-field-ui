# Relieve de las curvas de nivel

Recortes de los [Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) de Mapzen/Tilezen
(formato *terrarium*, zoom 12, unos 30 m por píxel; en Chile salen sobre todo de SRTM). Cada PNG
guarda la altura como `R·256 + G + B/256 − 32768` metros; `recortes.json` dice dónde está cada uno
(zoom y píxel de la esquina superior izquierda en Web Mercator). `../topo.py` los convierte en las
curvas de `../tfield_topo.c`.

| Recorte | Lugar |
|---|---|
| `antuco.png` | Volcán Antuco, Sierra Velluda y Laguna del Laja |
| `tricauco.png` | Cordillera de Tricauco (alto Biobío): lagunas Cañicura y Pirquinco |
| `sanramon.png` | Valle de Santiago y frente cordillerano (Falla San Ramón) |
| `malleco.png` | Cañón del río Malleco, en el viaducto de Collipulli |
| `comau.png` | Fiordo Comau (Hualaihué) |

Atribución de las fuentes: https://github.com/tilezen/joerd/blob/master/docs/attribution.md
