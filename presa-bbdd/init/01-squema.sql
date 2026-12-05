-- Lecturas periodicas de los sensores
CREATE TABLE lecturas (
  id           BIGSERIAL PRIMARY KEY,
  ts           TIMESTAMPTZ NOT NULL DEFAULT now(),
  nivel_agua   REAL,       -- unidad: valor ADC del sensor
  porcentaje_nivel_agua REAL, -- unidad: % del nivel de agua
  luminosidad  REAL,       -- valor ADC LDR
  vibracion    BOOLEAN     -- SW-420: detectada / no detectada
);
CREATE INDEX idx_lecturas_ts ON lecturas (ts DESC);

-- Lecturas periodicas de los sensores
CREATE TABLE actuadores (
  id           BIGSERIAL PRIMARY KEY,
  ts           TIMESTAMPTZ NOT NULL DEFAULT now(),
  compuerta  BOOLEAN,       -- ON / OFF
  leds BOOLEAN,   -- ON / OFF
  sirena  BOOLEAN,       -- ON / OFF
  bomba    BOOLEAN     -- ON / OFF
);
CREATE INDEX idx_actuadores_ts ON actuadores (ts DESC);

-- Estado de ordenes enviadas por el usuario
CREATE TABLE ordenes (
  id        BIGSERIAL PRIMARY KEY,
  ts        TIMESTAMPTZ NOT NULL DEFAULT now(),
  actuador  TEXT NOT NULL CHECK (actuador IN ('compuerta','leds','sirena', 'bomba')),
  accion    TEXT NOT NULL,   -- 'abrir','cerrar','on','off'
  origen    TEXT NOT NULL CHECK (origen IN ('esp32','usuario')),
  confirmada BOOLEAN DEFAULT FALSE  -- true cuando el ESP32 confirma la ejecución
);
CREATE INDEX idx_ordenes_ts ON ordenes (ts DESC);

