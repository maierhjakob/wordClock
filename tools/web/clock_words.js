// Browser/Node port of src/clock_words.cpp -- keep the two in step.
// Segments are [row, col, len]; categories match the C++ Category enum.

const WortuhrLogic = (() => {
  const CAT = {
    time: 'time',
    dot: 'dot',
    greeting: 'greeting',
    date: 'date',
    weather: 'weather',
    temp: 'temp',
  };

  // ZWOELF covers both 0 and 12. At the full hour the clock reads
  // "ein Uhr", not "eins Uhr".
  function hourWord(L, hour24, dropTrailingS) {
    const h12 = hour24 % 12;
    if (h12 === 0) return L.hours[11];
    if (h12 === 1 && dropTrailingS) return L.ein;
    return L.hours[h12 - 1];
  }

  // The grid holds UHR twice. Pick the one that follows the hour word when
  // the panel is read top-left to bottom-right, so it never reads
  // "UHR SIEBEN".
  function uhrFor(L, hour) {
    const [row, col, len] = hour;
    const [upRow, upCol] = L.time.UHR_UPPER;
    const upperWorks = row < upRow || (row === upRow && col + len <= upCol);
    return upperWorks ? L.time.UHR_UPPER : L.time.UHR_LOWER;
  }

  function buildTimeWords(L, hour24, minute, out) {
    const add = (seg) => out.push({ seg, cat: CAT.time });
    add(L.time.ES);
    add(L.time.IST);

    const step = Math.floor(minute / 5);
    let nextHour = false;

    switch (step) {
      case 0:
        break;
      case 1:
        add(L.time.MIN_FUENF); add(L.time.NACH);
        break;
      case 2:
        add(L.time.MIN_ZEHN); add(L.time.NACH);
        break;
      case 3:  // UEBER is reserved for VIERTEL
        add(L.time.VIERTEL); add(L.time.UEBER);
        break;
      case 4:  // ten before half -- nearer to HALB than to the full hour
        add(L.time.MIN_ZEHN); add(L.time.VOR); add(L.time.HALB);
        nextHour = true;
        break;
      case 5:
        add(L.time.MIN_FUENF); add(L.time.VOR); add(L.time.HALB);
        nextHour = true;
        break;
      case 6:
        add(L.time.HALB);
        nextHour = true;
        break;
      case 7:
        add(L.time.MIN_FUENF); add(L.time.NACH); add(L.time.HALB);
        nextHour = true;
        break;
      case 8:  // ten past half -- nearer to HALB than to the full hour
        add(L.time.MIN_ZEHN); add(L.time.NACH); add(L.time.HALB);
        nextHour = true;
        break;
      case 9:
        add(L.time.DREIVIERTEL);
        nextHour = true;
        break;
      case 10:
        add(L.time.MIN_ZEHN); add(L.time.VOR);
        nextHour = true;
        break;
      case 11:
        add(L.time.MIN_FUENF); add(L.time.VOR);
        nextHour = true;
        break;
      default:
        break;
    }

    const shown = (hour24 + (nextHour ? 1 : 0)) % 24;
    const fullHour = step === 0;

    const hour = hourWord(L, shown, fullHour);
    add(hour);
    if (fullHour) add(uhrFor(L, hour));
  }

  function buildMinuteDots(L, minute, out) {
    const dots = minute % 5;
    if (dots === 0) return;
    const [row, col] = L.minuteDots;
    out.push({ seg: [row, col, dots], cat: CAT.dot });
  }

  function buildGreeting(L, hour24, out) {
    const add = (seg) => out.push({ seg, cat: CAT.greeting });
    if (hour24 >= 5 && hour24 <= 10) {
      add(L.greetings.GUTEN); add(L.greetings.MORGEN);
    } else if (hour24 >= 11 && hour24 <= 16) {
      add(L.greetings.GUTEN); add(L.greetings.TAG);
    } else if (hour24 >= 17 && hour24 <= 22) {
      add(L.greetings.GUTEN); add(L.greetings.ABEND);
    } else {
      add(L.gute); add(L.greetings.NACHT);  // GUTE NACHT drops the N
    }
  }

  function buildDate(L, day, month, out) {
    if (day >= 1 && day <= 31) out.push({ seg: L.days[day], cat: CAT.date });
    if (month >= 1 && month <= 12) {
      out.push({ seg: L.months[month - 1], cat: CAT.date });
    }
  }

  function buildWeather(L, tempC, warmAboveC, coldBelowC, out) {
    if (tempC >= warmAboveC) {
      out.push({ seg: L.weather.WARM, cat: CAT.weather });
    } else if (tempC <= coldBelowC) {
      out.push({ seg: L.weather.KALT, cat: CAT.weather });
    }
  }

  function overlaps(a, b) {
    return a[0] === b[0] && a[1] < b[1] + b[2] && b[1] < a[1] + a[2];
  }

  // Touching in the same row would read as one longer number.
  function touches(a, b) {
    return a[0] === b[0] && a[1] <= b[1] + b[2] && b[1] <= a[1] + a[2];
  }

  // Whole degrees, spelled with the grid's digits. There is no minus sign,
  // so frost shows its magnitude (KALT is lit anyway). Picks a spot clear of
  // the day-of-month digits; if the only spot is the day itself, the date
  // keeps it and the temperature stays dark.
  function buildTemperature(L, tempC, avoid, out) {
    const value = Math.abs(Math.round(tempC));
    if (value > L.numbers[L.numbers.length - 1][0]) return;

    let fallback = null;
    for (const [v, seg] of L.numbers) {
      if (v !== value) continue;
      if (avoid && overlaps(seg, avoid)) continue;
      if (!avoid || !touches(seg, avoid)) {
        out.push({ seg, cat: CAT.temp });
        return true;
      }
      if (!fallback) fallback = seg;
    }
    if (!fallback) return false;
    out.push({ seg: fallback, cat: CAT.temp });
    return true;
  }

  // The C of NACHT stands in for the unit. While GUTE NACHT is lit the cell
  // belongs to both, so it takes turns: `unitPhase` false hands it back to
  // the greeting.
  function buildTempUnit(L, unitPhase, out) {
    const nachtLit = out.some(({ seg }) => seg === L.greetings.NACHT);
    if (nachtLit && !unitPhase) return;
    out.push({ seg: L.tempUnit, cat: CAT.temp });
  }

  // Everything the panel should light for one moment.
  function build(L, opts) {
    const {
      hour, minute, day, month,
      tempC = null,
      showDate = true,
      showGreeting = true,
      showTemperature = true,
      warmAbove = 20,
      coldBelow = 5,
      unitPhase = true,
    } = opts;

    const out = [];
    buildTimeWords(L, hour, minute, out);
    buildMinuteDots(L, minute, out);
    if (showGreeting) buildGreeting(L, hour, out);
    if (showDate) buildDate(L, day, month, out);
    if (tempC !== null) {
      buildWeather(L, tempC, warmAbove, coldBelow, out);
      if (showTemperature) {
        const dayDigits = showDate && day >= 1 && day <= 31 ? L.days[day] : null;
        if (buildTemperature(L, tempC, dayDigits, out)) {
          buildTempUnit(L, unitPhase, out);
        }
      }
    }
    return out;
  }

  // The lit cells read back as text, sorted by position rather than by the
  // order the code added them -- what matters is how the words read on the
  // panel, top-left to bottom-right.
  function reading(L, items) {
    return [...items].sort((x, y) => (x.seg[0] - y.seg[0]) || (x.seg[1] - y.seg[1]))
      .map(({ seg }) => {
      const [row, col, len] = seg;
      let word = '';
      for (let i = 0; i < len; i += 1) word += L.grid[row][col + i];
      return word;
    }).join(' ');
  }

  return { build, reading, CAT };
})();

if (typeof module !== 'undefined' && module.exports) {
  module.exports = WortuhrLogic;
}
