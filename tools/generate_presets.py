#!/usr/bin/env python3
"""Genera Source/PresetData.h. Edita las categorías y vuelve a ejecutar."""
from pathlib import Path

# nombre de categoría, (rangos) : tono, radio, intensidad, mezcla, corte, agudos, sat, dist, comp, ruido, ganancia
K = "tone char inten mix lo hi sat dist comp noise gain".split()
C = [
("Teléfonos clásicos", [(-2,2),(0,15),(80,100),(95,100),(280,420),(2800,3500),(12,35),(0,8),(20,45),(0,8),(-1,3)],
 "Teléfono Clásico|Disco de Baquelita|Línea de Casa|Auricular Negro|Operadora|Larga Distancia|Central Manual|Teléfono de Pared|Llamada de 1960|Línea de Cobre|Teléfono de Oficina|Recepción|Extensión del Pasillo|Llamada Internacional"),
("Teléfonos modernos", [(0,4),(0,20),(55,80),(90,100),(180,300),(5000,7500),(5,18),(0,4),(35,65),(0,3),(-1,2)],
 "Inalámbrico de Casa|Manos Libres|Videollamada|Voz por Internet|Altavoz de Mesa|Intercomunicador Digital|Conferencia|Llamada HD|Auricular Inalámbrico|Centro de Llamadas|Buzón de Voz|Portero Digital|Asistente de Voz|Línea Empresarial"),
("Teléfonos celulares", [(0,5),(5,25),(75,100),(92,100),(250,480),(3000,4300),(10,30),(2,18),(45,80),(0,10),(-1,3)],
 "Celular Estándar|Celular Antiguo|Mala Señal|Altavoz del Móvil|Llamada en la Calle|Celular de Tapa|Móvil 2G|Señal Débil|Nota de Voz|Llamada en el Auto|Móvil en el Bolsillo|Auricular Barato|Celular Saturado"),
("Radios antiguas", [(-6,0),(70,100),(75,100),(92,100),(150,350),(3000,5000),(30,60),(5,20),(30,60),(15,45),(0,4)],
 "Radio Antigua|Radio de Válvulas|Noticiero de 1940|Radionovela|Gramófono Radial|Radio de Madera|Transmisión Lejana|Onda Corta|Locutor de Época|Radio de Galena|Parte de Guerra|Sala de la Abuela|Boletín Histórico|Dial Gastado"),
("Radios modernas", [(1,6),(75,100),(35,60),(85,100),(60,150),(9000,15000),(5,20),(0,3),(50,85),(0,3),(-1,2)],
 "Radio Moderna|Locutor de Estudio|Programa Matutino|Radio Digital|Podcast al Aire|Radio del Auto|Radio Portátil|Spot Publicitario|Radio Juvenil|Deportes en Vivo|Entrevista Radial|Cabina de Emisora|Radio de Cocina|Altavoz Compacto"),
("Radios AM y FM", [(-4,5),(65,100),(55,90),(90,100),(90,400),(3800,13000),(8,35),(0,10),(40,75),(0,30),(-1,3)],
 "Radio AM|Radio FM|AM Nocturna|AM Deportiva|FM Cálida|FM Brillante|AM con Estática|FM Comercial|AM Rural|FM Cultural|AM Saturada|FM Lejana|AM de Bolsillo|FM Estación Local"),
("Voces telefónicas agudas", [(5,11),(0,30),(70,100),(90,100),(550,1100),(4000,6500),(8,30),(0,10),(25,60),(0,8),(-1,4)],
 "Teléfono Agudo|Voz de Hojalata|Auricular Fino|Llamada Brillante|Agudo Cristalino|Voz Nasal|Teléfono de Juguete|Línea Delgada|Silbido de Línea|Agudo Metálico|Voz Pequeña|Agudo Comprimido|Filo Telefónico"),
("Voces telefónicas graves", [(-11,-5),(5,30),(65,95),(90,100),(120,260),(1800,2900),(10,35),(0,8),(25,60),(0,8),(0,5)],
 "Teléfono Grave|Voz Apagada|Auricular Tapado|Línea Profunda|Grave Cálido|Llamada Nocturna|Voz tras la Pared|Teléfono Pesado|Grave Antiguo|Voz Opaca|Línea Húmeda|Grave Comprimido|Voz Lejana"),
("Efectos telefónicos fuertes", [(-1,6),(0,35),(95,100),(100,100),(500,850),(2100,3100),(45,75),(20,45),(60,90),(0,20),(0,6)],
 "Teléfono Fuerte|Banda Extrema|Grito al Teléfono|Línea Quemada|Teléfono Comprimido|Filtro Duro|Llamada Intensa|Saturación Telefónica|Voz Aplastada|Golpe de Línea|Megateléfono|Banda Estrecha|Presión Máxima"),
("Efectos telefónicos suaves", [(-2,3),(0,25),(30,55),(50,80),(180,320),(4500,7000),(3,15),(0,2),(10,35),(0,4),(-1,1)],
 "Teléfono Suave|Toque Telefónico|Llamada Limpia|Color Sutil|Voz Cercana|Línea Amable|Coro Suave|Puente Musical|Verso Íntimo|Mezcla Ligera|Brillo Discreto|Fondo de Llamada|Efecto Delicado"),
("Voces distorsionadas", [(-4,6),(20,85),(75,100),(80,100),(250,700),(2500,5500),(55,95),(40,95),(30,75),(0,25),(-2,5)],
 "Radio Distorsionada|Teléfono con Distorsión|Altavoz Roto|Voz Quemada|Cono Rasgado|Sobrecarga|Fuzz Telefónico|Señal Rota|Grito Distorsionado|Cable Dañado|Lo-Fi Agresivo|Transistor al Límite|Voz Industrial"),
("Efectos de comunicación", [(0,7),(30,90),(85,100),(100,100),(350,750),(2400,4200),(25,60),(8,40),(55,95),(8,45),(-1,4)],
 "Walkie-Talkie|Radio de Emergencia|Radio Policial|Torre de Control|Piloto de Avión|Astronauta|Radio Militar|Megáfono|Anuncio de Estación|Submarino|Radio Taxi|Radio de Obra|Interfono de Seguridad"),
("Efectos de cabina", [(-3,4),(0,45),(80,100),(92,100),(220,520),(2500,3900),(20,55),(3,22),(30,70),(5,30),(-1,4)],
 "Teléfono de Cabina|Cabina en la Lluvia|Cabina de Monedas|Cabina de Carretera|Cabina de Aeropuerto|Cabina Londinense|Cabina Vieja|Cabina del Hotel|Cabina de Estación|Cobro Revertido|Cabina Averiada|Cabina Nocturna|Portero de Edificio"),
("Efectos vintage", [(-5,3),(25,85),(70,95),(80,100),(180,500),(2600,5200),(25,65),(3,28),(20,55),(10,50),(-1,4)],
 "Teléfono Retro|Radio Vintage|Cinta Antigua|Cine Clásico|Archivo Sonoro|Disco Rayado|Años Veinte|Años Cincuenta|Transistor de 1965|Televisor Antiguo|Dictáfono|Contestadora de Cinta|Memoria Lejana"),
("Efectos creativos", [(-10,10),(0,100),(50,100),(55,100),(80,1500),(1500,9000),(0,80),(0,60),(0,90),(0,40),(-3,5)],
 "Voz de Robot|Extraterrestre|Dentro de una Lata|Bajo el Agua|Muñeco Parlante|Videojuego Retro|Sueño Radial|Fantasma en la Línea|Intro Musical|Ruptura de Verso|Voz en Miniatura|Señal del Futuro|Transición Filtrada"),
]

def halton(i, base):
    f, r = 1.0, 0.0
    while i:
        f /= base; r += f * (i % base); i //= base
    return r

rows, n = [], 0
for ci, (cat, rng, names) in enumerate(C):
    for j, name in enumerate(names.split("|")):
        n += 1
        p = {}
        for k, (a, b), base in zip(K, rng, [2,3,5,7,11,13,17,19,23,29,31]):
            x = a + (b - a) * halton(j + 1 + ci * 3, base)
            if k in ("lo", "hi"): x = a * (b / a) ** halton(j + 1 + ci * 3, base)
            p[k] = round(x, 1)
        # Compensación aproximada de volumen: más saturación/compresión => menos salida
        vol = round(1.0 - 0.04 * p["sat"] - 0.05 * p["dist"] - 0.02 * p["comp"] - 0.3 * max(0, p["gain"]), 1)
        v = [p["gain"], p["tone"], p["char"], p["inten"], p["mix"], p["lo"], p["hi"], vol,
             p["sat"], p["dist"], p["comp"], p["noise"]]
        rows.append('    { "%s", %d, { %s } },' % (name, ci, ", ".join("%.1ff" % x for x in v)))
assert len(C) == 15 and n == 200, (len(C), n)

out = ["// Generado por tools/generate_presets.py. No editar a mano.", "#pragma once",
       '#include "dsp/PhoneDSP.h"', "", "namespace cpe {",
       "struct Preset { const char* name; int category; Params params; };",
       "constexpr int kNumCategories = 15;", "constexpr int kNumPresets = 200;",
       "inline const char* const kCategories[kNumCategories] = {"]
out += ['    "%s",' % c[0] for c in C]
out += ["};", "inline const Preset kPresets[kNumPresets] = {"] + rows + ["};", "} // namespace cpe", ""]
Path(__file__).resolve().parent.parent.joinpath("Source/PresetData.h").write_text("\n".join(out), encoding="utf-8")
print(n, "presets")
