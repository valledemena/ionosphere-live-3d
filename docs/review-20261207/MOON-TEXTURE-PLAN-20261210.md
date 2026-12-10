# Plan: textura de la Luna (y su relación con el viento solar)

Estado: **PLAN SOLO** (pedido del usuario). No implementado.

## Contexto actual (medido en origin/master)

- `HeliosphereProbes` dibuja la Luna como esfera low-poly (12x8) a 60 R_E de
  órbita con radio ilustrativo de 1 R_E (el real es ~0.27), color plano gris
  `(0.65, 0.67, 0.70)`, sin UVs, sin textura y sin iluminación.
- Órbita modelo: `0.02 rad/s` sobre el reloj real (no efemérides, no coherente
  con replay). Declarado en el tooltip.
- La relación con el viento solar es narrativa: la Luna está inmersa en el
  viento solar (sin magnetosfera propia) y sirve de referencia de escala en la
  vista heliosférica.

## Objetivo

Dar a la Luna una textura de resolución razonable y una iluminación solar
simple, de forma que se lea como un cuerpo real dentro del viento solar, sin
salir del principio "modelo declarado, no efemérides".

## Diseño propuesto

1. **Geometría con UVs**: añadir atributo `vec2 aUV` a la esfera (u = i/NU,
   v = j/NV) y `layout(location=1)`. Mismo número de vértices.
2. **Textura equirectangular**: mapa lunar de albedo en 1024x512 (o 2048x1024)
   cargado con stb_image (ya usado por el proyecto) y subido a GL_TEXTURE_2D.
   - Candidatos de origen (dominio público / uso educativo, a fijar en
     ASSETS.md con procedencia y licencia): mosaico de albedo LRO WAC
     (NASA), o mapa lunar clásico de visible Earth.
   - Regla del proyecto: si el asset no está o su licencia no es clara, se
     mantiene el color plano declarado; nunca se inventa una textura.
3. **Iluminación solar**: en el vertex shader pasar la normal
   (`normalize(aPos)`) y en el fragment shader
   `light = clamp(dot(n, u_sunDir), 0.0, 1.0)`, con suelo ambiental declarado
   (p. ej. 0.05). El terminador lunar queda coherente con el terrestre.
4. **Relación con el viento solar (visual, declarada)**:
   - La Luna se dibuja iluminada por el Sol y, opcionalmente, con una estela
     sutil en el lado antisolar (cono de baja opacidad) que sugiere la
     interacción con el plasma. Etiqueta en el tooltip: "modelo ilustrativo,
     no física medida".
   - No se simula la estela del viento solar; solo se insinúa.
5. **Escala y órbita**: mantener órbita 60 R_E; subir el radio ilustrativo de
   1.0 a 1.5 R_E solo si la textura se lee mal a 60 R_E (declarado). El real
   sería 0.27.
6. **Settings**: `moonCrossingEnabled` ya existe; la textura no añade flag
   (si el asset está, se usa; si no, color plano).

## Pasos de implementación (cada uno con V/A)

1. `MoonTexture` en HeliosphereProbes: UVs + sampler + carga de textura con
   fallback a color plano. V/A: build; golden GL (M-8) con la esfera pequeña
   visible.
2. Iluminación solar (`u_sunDir`). V/A: golden GL OFF/ON.
3. Asset final + ASSETS.md (procedencia, licencia, resolución). V/A: el CI
   golden no cambia sin regenerar el golden justificado.
4. (Opcional) estela antisolar declarada.

## Riesgos

- Licencia del asset: si no es clara, no se cometea.
- La tolerancia del golden GL puede requerir regeneración justificada del
  golden al cambiar la Luna (documentar el cambio en el PR).
- A 60 R_E y radio 1 R_E la Luna ocupa pocos píxeles: la textura puede no
  apreciarse hasta hacer zoom heliosférico (hasta 200 R_E).

## Preguntas abiertas (para cuando se implemente)

- Origen preferido de la textura (LRO WAC vs mapa clásico).
- ¿Quieres la estela antisolar insinuada o solo textura + luz?
- ¿Radio ilustrativo 1 o 1.5 R_E?
