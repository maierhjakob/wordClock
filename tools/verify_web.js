// Cross-check the browser clock logic against the C++ firmware logic.
//
// The word rules exist twice -- src/clock_words.cpp for the ESP32 and
// tools/web/clock_words.js for the preview -- so they can silently drift
// apart. This runs every minute of a day through both and diffs the reading.
//
//   pio run -e sim && node tools/verify_web.js

const { execFileSync } = require('child_process');
const fs = require('fs');
const path = require('path');

const HERE = __dirname;
const ROOT = path.dirname(HERE);
const SIM = path.join(ROOT, '.pio', 'build', 'sim', 'program');

if (!fs.existsSync(SIM)) {
  console.error(`simulator not built: ${SIM}\n  run:  pio run -e sim`);
  process.exit(1);
}

const LAYOUT = JSON.parse(
  fs.readFileSync(path.join(HERE, 'web', 'layout.json'), 'utf8'));
const WortuhrLogic = require('./web/clock_words.js');

const DAY = 6;
const MONTH = 8;

let checked = 0;
const mismatches = [];

for (let hour = 0; hour < 24; hour += 1) {
  for (let minute = 0; minute < 60; minute += 1) {
    // Line 3 of the simulator output is the reading.
    const out = execFileSync(SIM, [String(hour), String(minute),
      String(DAY), String(MONTH)], { encoding: 'utf8' });
    const cpp = out.split('\n')[2].trim();

    const items = WortuhrLogic.build(LAYOUT, {
      hour, minute, day: DAY, month: MONTH, tempC: null,
    });
    const js = WortuhrLogic.reading(LAYOUT, items).trim();

    checked += 1;
    if (cpp !== js) {
      mismatches.push(`${String(hour).padStart(2, '0')}:`
        + `${String(minute).padStart(2, '0')}\n    C++: ${cpp}\n    JS : ${js}`);
    }
  }
}

console.log(`checked ${checked} minutes`);
if (mismatches.length) {
  console.error(`\n${mismatches.length} MISMATCHES:\n`);
  for (const m of mismatches.slice(0, 20)) console.error(`  ${m}`);
  process.exit(1);
}
console.log('C++ and JavaScript agree on every minute of the day.');
