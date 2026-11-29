// Pala One single-page app. No build step: plain ES5-style script over the
// JSON API in src/web/api.cpp. The pure helpers at the top are exported as
// Pala.app so host tests can run them without a DOM.
(function (G) {
  'use strict';
  var P = G.Pala || (G.Pala = {});

  var DICT = {
    en: {
      'nav.library': 'Library', 'nav.reader': 'Read & find', 'nav.bookmarks': 'Bookmarks', 'nav.screensavers': 'Screensavers', 'nav.settings': 'Settings',
      'theme.dark': 'Dark', 'theme.light': 'Light', 'loading': 'Loading…', 'save': 'Save', 'saved': 'Saved', 'cancel': 'Cancel', 'delete': 'Delete', 'download': 'Download',
      'confirm.delete': 'Delete “%1”?', 'err.network': 'The device did not answer. Is it still on the Upload screen?', 'err.generic': 'Something went wrong',
      'storage': 'Storage', 'storage.free': '%1 free of %2', 'books': 'Books', 'folders': 'Folders', 'free': 'Free', 'firmware': 'Firmware',
      'add.title': 'Add books', 'add.choose': '+ Add books', 'add.options': 'Options', 'add.drop': 'Drop .epub, .txt, .md or .pbt files here, or tap + Add books', 'add.pack': 'Pack automatically (PBT1, saves space)',
      'add.packHint': 'Text is compressed in the browser and stays seekable on the device. Turn off to upload plain .txt / .md.',
      'add.epubAs': 'EPUB becomes', 'add.frontMatter': 'Skip cover, contents and copyright pages', 'add.md': 'Markdown (italics, headings)', 'add.txt': 'Plain text', 'add.upload': 'Upload %1', 'add.clear': 'Clear finished',
      'q.converting': 'Converting…', 'q.ready': 'Ready', 'q.uploading': 'Uploading %1%', 'q.done': 'Uploaded', 'q.exists': 'A book with this name already exists',
      'q.savings': '%1 → %2 (%3 smaller)', 'q.chapters': '%1 chapters', 'q.by': 'by %1', 'q.preview': 'Preview', 'q.remove': 'Remove',
      'e.drm': 'This EPUB is DRM-protected and cannot be converted.', 'e.not_zip': 'Not a valid EPUB (ZIP) file.', 'e.not_epub': 'This ZIP has no EPUB package.',
      'e.zip64': 'ZIP64 EPUBs are not supported.', 'e.zip_method': 'This EPUB uses an unsupported compression method.', 'e.empty': 'No readable text found.',
      'e.too_big': 'Too large to pack (max 2 MB of text). Turn off packing to upload it plain.', 'e.mismatch': 'The packed copy did not match the book on the device. Nothing was changed.', 'e.exists': 'A packed copy with this name already exists.', 'e.aborted': 'The upload was interrupted. Nothing was changed.', 'e.missing': 'This book is no longer on the device.', 'e.bad_pbt': 'Not a valid packed book (.pbt).',
      'e.full': 'Not enough free space on the device.', 'e.type': 'Unsupported file type.', 'e.old_browser': 'This browser cannot convert or pack books (needs Compression Streams).',
      'folder.all': 'All', 'folder.new': 'New folder', 'folder.create': 'Create', 'folder.none': 'No folders yet.', 'folder.root': 'Library root', 'folder.hint': 'Use / for nested folders.',
      'book.none': 'No books yet. Add some above.', 'book.filter': 'Filter books', 'book.page': 'page %1', 'book.read': 'Read & find', 'book.move': 'Move to',
      'book.col.book': 'Book', 'book.col.folder': 'Folder', 'book.col.format': 'Fmt', 'book.col.size': 'Size', 'book.col.page': 'Page', 'book.more': '···',
      'book.asMd': 'Render as Markdown', 'book.pack': 'Pack', 'book.packAll': 'Pack existing (%1)', 'book.packing': 'Packing %1 of %2: %3',
      'book.packed': '%1 books packed, %2 freed', 'book.packHint': 'Uncompressed books are packed in this browser; progress, bookmarks and folders stay.',
      'book.asTxt': 'Render as plain text', 'book.moved': 'Moved', 'book.deleted': 'Deleted',
      'read.choose': 'Choose a book', 'read.loaded': '%1 loaded', 'read.find': 'Find in book', 'read.go': 'Find', 'read.hits': '%1 matches', 'read.more': 'first %1 shown',
      'read.none': 'No matches', 'read.jump': 'Open the device here', 'read.jumped': 'The device will open at byte %1', 'read.page': 'Go to page', 'read.pageSet': 'The device will open at page %1',
      'read.current': 'Current page on device: %1',
      'bm.none': 'No bookmarks yet. Set them on the device while reading.', 'bm.export': 'Export all', 'bm.show': 'Show page', 'bm.page': 'Page %1',
      'ss.editor': 'Make a screensaver', 'ss.source': 'Image or .bin', 'ss.fit': 'Fit', 'ss.fill': 'Fill', 'ss.rotate': 'Rotate', 'ss.reset': 'Reset', 'ss.zoom': 'Zoom',
      'ss.panX': 'Move ←→', 'ss.panY': 'Move ↑↓', 'ss.brightness': 'Brightness', 'ss.contrast': 'Contrast', 'ss.threshold': 'Threshold', 'ss.method': 'Dithering',
      'ss.floyd': 'Floyd–Steinberg', 'ss.thresholdOnly': 'Threshold only', 'ss.invert': 'Invert', 'ss.dest': 'Save to', 'ss.auto': 'Next free slot', 'ss.single': 'Single image',
      'ss.slot': 'Slot %1', 'ss.upload': 'Send to device', 'ss.sent': 'Screensaver saved', 'ss.noImage': 'Choose an image first', 'ss.mode': 'Rotation', 'ss.modeSingle': 'Single image',
      'ss.modeCycle': 'Cycle through slots', 'ss.modeShuffle': 'Shuffle slots', 'ss.slots': 'Slots', 'ss.empty': 'empty', 'ss.use': 'Use as single', 'ss.noSingle': 'No single image yet.',
      'ss.hint': 'Drag to move, scroll or pinch to zoom. 250 × 122 pixels, black and white.', 'ss.full': 'All slots are full',
      'set.cat.reading': 'Reading', 'set.cat.device': 'Device', 'set.cat.controls': 'Controls', 'set.cat.wifi': 'Wi-Fi', 'set.cat.system': 'System',
      'set.language': 'Device language', 'set.device': 'Device', 'set.header': 'Library header title', 'set.headerHint': 'Empty restores “%1”.', 'set.flip': 'Flip the screen (rotate 180°)',
      'set.icons': 'Status icons', 'set.sleepIcon': 'Show the sleep-timer icon', 'set.battery': 'Show battery indicators', 'set.menu': 'Library menu', 'set.menuHint': 'Order of the system entries under your books. Hidden entries stay reachable from Settings on the device.',
      'set.slotN': 'Position %1', 'set.hidden': '— hidden —', 'set.menuReset': 'Restore default order', 'set.reading': 'Reading', 'set.font': 'Font size', 'set.lineGap': 'Line spacing',
      'set.sleep': 'Sleep after', 'set.bionic': 'Bionic reading (bold word starts)', 'set.hgap': 'Half-height paragraph gaps', 'set.noScr': 'No screensaver (keep the page on sleep)',
      'set.lockSleep': 'Lock when going to sleep', 'set.darkMode': 'Dark mode (invert e-ink display)', 'set.buttons': 'Button gestures', 'set.buttonsHint': 'Next, Home and Menu must stay assigned.',
      'set.timings': 'Click timings (ms)', 'set.default': 'default %1', 'set.wifi': 'Add or update network', 'set.wifiSaved': 'Saved networks', 'set.wifiNone': 'No Wi-Fi networks saved yet (hotspot only).', 'set.wifiProtected': 'password set', 'set.wifiOpen': 'open', 'set.wifiNeedSsid': 'Enter a network name first.', 'set.ssid': 'Network name', 'set.pass': 'Password', 'set.passKeep': 'Leave empty for open / keep existing',
      'set.wifiHint': 'Up to %1 networks. The device joins the strongest known Wi-Fi on Upload or Update, or starts its hotspot.', 'set.display': 'Reading display', 'set.statusbar': 'Status bar', 'set.lockIcon': 'Show the lock icon',
      'set.bmToggle': 'Bookmark button toggles (second press removes)', 'set.status': 'Device status', 'backup.title': 'Backup & restore', 'backup.desc': 'Export settings, reading progress, and bookmarks as JSON. Saved Wi-Fi credentials are never included.', 'backup.download': 'Download backup', 'backup.restore': 'Restore from backup', 'backup.confirm': 'Restore settings and %1 book entries from this backup? Saved progress for those books will be overwritten.', 'backup.badFile': 'Not a valid Pala One backup file.', 'backup.restored': 'Restored %1 books (%2 in library) and %3 bookmarks.',
      'set.reset': 'Factory reset', 'set.resetText': 'Deletes all books, bookmarks, reading progress and settings, then restarts.',
      'set.resetConfirm': 'I understand this cannot be undone', 'set.resetGo': 'Erase everything', 'set.resetDone': 'Reset complete. The device is restarting.',
      'g.short': 'Single click', 'g.double': 'Double click', 'g.triple': 'Triple click', 'g.quad': 'Quadruple click', 'g.long': 'Long press', 'g.extraLong': 'Very long press', 'g.clickHold': 'Click, then hold',
      'a.0': 'Nothing', 'a.1': 'Next', 'a.2': 'Previous', 'a.3': 'Menu / select', 'a.4': 'Lock', 'a.5': 'Home', 'a.6': 'Bookmark', 'a.7': 'Rotate screen', 'a.8': 'Dark mode',
      't.gap': 'Gap between clicks', 't.sequence': 'Whole click sequence', 't.long': 'Long press', 't.veryLong': 'Very long press', 't.debounce': 'Debounce',
      'm.2': 'Bookmarks', 'm.5': 'Statistics', 'm.6': 'Device', 'm.7': 'Update', 'm.8': 'Upload', 'm.9': 'Settings',
      'sb.0': 'Full', 'sb.1': 'Minimal', 'sb.2': 'Hidden', 'font.8': 'Small', 'font.10': 'Medium', 'font.12': 'Large', 'font.14': 'Extra large',
      'gap.0': 'Tight', 'gap.1': 'Normal', 'gap.2': 'Relaxed', 'gap.3': 'Loose',
      'st.uptime': 'Uptime', 'st.heap': 'Free memory', 'st.network': 'Network', 'st.sta': 'Wi-Fi %1', 'st.ap': 'Own hotspot', 'st.off': 'Offline', 'st.build': 'Build'
    },
    de: {
      'nav.library': 'Bibliothek', 'nav.reader': 'Lesen & suchen', 'nav.bookmarks': 'Lesezeichen', 'nav.screensavers': 'Bildschirmschoner', 'nav.settings': 'Einstellungen',
      'theme.dark': 'Dunkel', 'theme.light': 'Hell', 'loading': 'Lädt…', 'save': 'Speichern', 'saved': 'Gespeichert', 'cancel': 'Abbrechen', 'delete': 'Löschen', 'download': 'Herunterladen',
      'confirm.delete': '„%1“ löschen?', 'err.network': 'Das Gerät antwortet nicht. Ist noch der Upload-Bildschirm offen?', 'err.generic': 'Etwas ist schiefgelaufen',
      'storage': 'Speicher', 'storage.free': '%1 frei von %2', 'books': 'Bücher', 'folders': 'Ordner', 'free': 'Frei', 'firmware': 'Firmware',
      'add.title': 'Bücher hinzufügen', 'add.choose': '+ Bücher wählen', 'add.options': 'Optionen', 'add.drop': '.epub-, .txt-, .md- oder .pbt-Dateien hier ablegen oder + Bücher wählen', 'add.pack': 'Automatisch packen (PBT1, spart Platz)',
      'add.packHint': 'Der Text wird im Browser komprimiert und bleibt auf dem Gerät durchsuchbar. Aus: unkomprimiert als .txt / .md hochladen.',
      'add.epubAs': 'EPUB wird zu', 'add.frontMatter': 'Cover, Inhaltsverzeichnis und Impressum überspringen', 'add.md': 'Markdown (Kursiv, Überschriften)', 'add.txt': 'Reiner Text', 'add.upload': '%1 hochladen', 'add.clear': 'Fertige entfernen',
      'q.converting': 'Wird umgewandelt…', 'q.ready': 'Bereit', 'q.uploading': 'Lädt hoch %1%', 'q.done': 'Hochgeladen', 'q.exists': 'Ein Buch mit diesem Namen gibt es schon',
      'q.savings': '%1 → %2 (%3 kleiner)', 'q.chapters': '%1 Kapitel', 'q.by': 'von %1', 'q.preview': 'Vorschau', 'q.remove': 'Entfernen',
      'e.drm': 'Dieses EPUB ist DRM-geschützt und kann nicht umgewandelt werden.', 'e.not_zip': 'Keine gültige EPUB-(ZIP-)Datei.', 'e.not_epub': 'Dieses ZIP enthält kein EPUB-Paket.',
      'e.zip64': 'ZIP64-EPUBs werden nicht unterstützt.', 'e.zip_method': 'Dieses EPUB nutzt eine nicht unterstützte Kompression.', 'e.empty': 'Kein lesbarer Text gefunden.',
      'e.too_big': 'Zu groß zum Packen (max. 2 MB Text). Packen ausschalten, um es unkomprimiert hochzuladen.', 'e.mismatch': 'Die gepackte Kopie passte nicht zum Buch auf dem Gerät. Nichts wurde geändert.', 'e.exists': 'Eine gepackte Kopie mit diesem Namen gibt es schon.', 'e.aborted': 'Die Übertragung wurde unterbrochen. Nichts wurde geändert.', 'e.missing': 'Dieses Buch ist nicht mehr auf dem Gerät.', 'e.bad_pbt': 'Kein gültiges gepacktes Buch (.pbt).',
      'e.full': 'Nicht genug freier Speicher auf dem Gerät.', 'e.type': 'Dateityp wird nicht unterstützt.', 'e.old_browser': 'Dieser Browser kann Bücher nicht umwandeln oder packen (Compression Streams fehlen).',
      'folder.all': 'Alle', 'folder.new': 'Neuer Ordner', 'folder.create': 'Anlegen', 'folder.none': 'Noch keine Ordner.', 'folder.root': 'Bibliothek (oberste Ebene)', 'folder.hint': 'Mit / verschachteln.',
      'book.none': 'Noch keine Bücher. Oben hinzufügen.', 'book.filter': 'Bücher filtern', 'book.page': 'Seite %1', 'book.read': 'Lesen & suchen', 'book.move': 'Verschieben nach',
      'book.col.book': 'Buch', 'book.col.folder': 'Ordner', 'book.col.format': 'Fmt', 'book.col.size': 'Größe', 'book.col.page': 'Seite', 'book.more': '···',
      'book.asMd': 'Als Markdown darstellen', 'book.pack': 'Packen', 'book.packAll': 'Vorhandene packen (%1)', 'book.packing': 'Packe %1 von %2: %3',
      'book.packed': '%1 Bücher gepackt, %2 frei geworden', 'book.packHint': 'Unkomprimierte Bücher werden in diesem Browser gepackt; Fortschritt, Lesezeichen und Ordner bleiben.',
      'book.asTxt': 'Als reinen Text darstellen', 'book.moved': 'Verschoben', 'book.deleted': 'Gelöscht',
      'read.choose': 'Buch wählen', 'read.loaded': '%1 geladen', 'read.find': 'Im Buch suchen', 'read.go': 'Suchen', 'read.hits': '%1 Treffer', 'read.more': 'die ersten %1 angezeigt',
      'read.none': 'Keine Treffer', 'read.jump': 'Gerät hier öffnen', 'read.jumped': 'Das Gerät öffnet bei Byte %1', 'read.page': 'Zu Seite', 'read.pageSet': 'Das Gerät öffnet auf Seite %1',
      'read.current': 'Aktuelle Seite auf dem Gerät: %1',
      'bm.none': 'Noch keine Lesezeichen. Sie werden beim Lesen auf dem Gerät gesetzt.', 'bm.export': 'Alle exportieren', 'bm.show': 'Seite zeigen', 'bm.page': 'Seite %1',
      'ss.editor': 'Bildschirmschoner erstellen', 'ss.source': 'Bild oder .bin', 'ss.fit': 'Einpassen', 'ss.fill': 'Füllen', 'ss.rotate': 'Drehen', 'ss.reset': 'Zurücksetzen', 'ss.zoom': 'Zoom',
      'ss.panX': 'Verschieben ←→', 'ss.panY': 'Verschieben ↑↓', 'ss.brightness': 'Helligkeit', 'ss.contrast': 'Kontrast', 'ss.threshold': 'Schwelle', 'ss.method': 'Rasterung',
      'ss.floyd': 'Floyd–Steinberg', 'ss.thresholdOnly': 'Nur Schwelle', 'ss.invert': 'Invertieren', 'ss.dest': 'Speichern in', 'ss.auto': 'Nächster freier Platz', 'ss.single': 'Einzelbild',
      'ss.slot': 'Platz %1', 'ss.upload': 'An Gerät senden', 'ss.sent': 'Bildschirmschoner gespeichert', 'ss.noImage': 'Zuerst ein Bild wählen', 'ss.mode': 'Wechsel', 'ss.modeSingle': 'Einzelbild',
      'ss.modeCycle': 'Plätze der Reihe nach', 'ss.modeShuffle': 'Plätze zufällig', 'ss.slots': 'Plätze', 'ss.empty': 'leer', 'ss.use': 'Als Einzelbild', 'ss.noSingle': 'Noch kein Einzelbild.',
      'ss.hint': 'Ziehen zum Verschieben, scrollen oder zoomen per Geste. 250 × 122 Pixel, schwarz-weiß.', 'ss.full': 'Alle Plätze sind belegt',
      'set.cat.reading': 'Lesen', 'set.cat.device': 'Gerät', 'set.cat.controls': 'Tasten', 'set.cat.wifi': 'WLAN', 'set.cat.system': 'System',
      'set.language': 'Gerätesprache', 'set.device': 'Gerät', 'set.header': 'Titel der Bibliothek', 'set.headerHint': 'Leer stellt „%1“ wieder her.', 'set.flip': 'Bildschirm drehen (180°)',
      'set.icons': 'Statussymbole', 'set.sleepIcon': 'Symbol für den Schlaf-Timer zeigen', 'set.battery': 'Akkuanzeige zeigen', 'set.menu': 'Bibliotheksmenü', 'set.menuHint': 'Reihenfolge der Systemeinträge unter den Büchern. Ausgeblendete bleiben über die Einstellungen am Gerät erreichbar.',
      'set.slotN': 'Position %1', 'set.hidden': '— ausgeblendet —', 'set.menuReset': 'Standardreihenfolge', 'set.reading': 'Lesen', 'set.font': 'Schriftgröße', 'set.lineGap': 'Zeilenabstand',
      'set.sleep': 'Schlafen nach', 'set.bionic': 'Bionic Reading (Wortanfänge fett)', 'set.hgap': 'Halbe Absatzabstände', 'set.noScr': 'Kein Bildschirmschoner (Seite bleibt stehen)',
      'set.lockSleep': 'Beim Einschlafen sperren', 'set.darkMode': 'Dunkelmodus (E-Ink invertieren)', 'set.buttons': 'Tastengesten', 'set.buttonsHint': 'Weiter, Start und Menü müssen belegt bleiben.',
      'set.timings': 'Klick-Zeiten (ms)', 'set.default': 'Standard %1', 'set.wifi': 'Netzwerk hinzufügen oder aktualisieren', 'set.wifiSaved': 'Gespeicherte Netzwerke', 'set.wifiNone': 'Noch keine WLANs gespeichert (nur Hotspot).', 'set.wifiProtected': 'mit Passwort', 'set.wifiOpen': 'offen', 'set.wifiNeedSsid': 'Zuerst einen Netzwerknamen eingeben.', 'set.ssid': 'Netzwerkname', 'set.pass': 'Passwort', 'set.passKeep': 'Leer = offen / bestehendes behalten',
      'set.wifiHint': 'Bis zu %1 Netzwerke. Das Gerät wählt automatisch das stärkste bekannte WLAN oder startet den Hotspot.', 'set.display': 'Leseanzeige', 'set.statusbar': 'Statusleiste', 'set.lockIcon': 'Schloss-Symbol zeigen',
      'set.bmToggle': 'Lesezeichen-Taste schaltet um (zweiter Druck entfernt)', 'set.status': 'Gerätestatus', 'backup.title': 'Sicherung & Wiederherstellung', 'backup.desc': 'Einstellungen, Lesefortschritt und Lesezeichen als JSON exportieren. WLAN-Zugangsdaten werden nicht exportiert.', 'backup.download': 'Sicherung herunterladen', 'backup.restore': 'Aus Sicherung wiederherstellen', 'backup.confirm': 'Einstellungen und %1 Bucheinträge aus der Sicherung wiederherstellen? Gespeicherter Fortschritt dieser Bücher wird überschrieben.', 'backup.badFile': 'Keine gültige Pala-One-Sicherungsdatei.', 'backup.restored': '%1 Bücher (%2 in Bibliothek) und %3 Lesezeichen wiederhergestellt.',
      'set.reset': 'Werkseinstellungen', 'set.resetText': 'Löscht alle Bücher, Lesezeichen, den Lesefortschritt und alle Einstellungen und startet neu.',
      'set.resetConfirm': 'Mir ist klar, dass das nicht rückgängig zu machen ist', 'set.resetGo': 'Alles löschen', 'set.resetDone': 'Zurückgesetzt. Das Gerät startet neu.',
      'g.short': 'Einfachklick', 'g.double': 'Doppelklick', 'g.triple': 'Dreifachklick', 'g.quad': 'Vierfachklick', 'g.long': 'Langer Druck', 'g.extraLong': 'Sehr langer Druck', 'g.clickHold': 'Klick, dann halten',
      'a.0': 'Nichts', 'a.1': 'Weiter', 'a.2': 'Zurück', 'a.3': 'Menü / Auswahl', 'a.4': 'Sperren', 'a.5': 'Start', 'a.6': 'Lesezeichen', 'a.7': 'Bildschirm drehen', 'a.8': 'Dunkelmodus',
      't.gap': 'Pause zwischen Klicks', 't.sequence': 'Ganze Klickfolge', 't.long': 'Langer Druck', 't.veryLong': 'Sehr langer Druck', 't.debounce': 'Entprellen',
      'm.2': 'Lesezeichen', 'm.5': 'Statistik', 'm.6': 'Gerät', 'm.7': 'Update', 'm.8': 'Upload', 'm.9': 'Einstellungen',
      'sb.0': 'Voll', 'sb.1': 'Minimal', 'sb.2': 'Aus', 'font.8': 'Klein', 'font.10': 'Mittel', 'font.12': 'Groß', 'font.14': 'Sehr groß',
      'gap.0': 'Eng', 'gap.1': 'Normal', 'gap.2': 'Locker', 'gap.3': 'Weit',
      'st.uptime': 'Laufzeit', 'st.heap': 'Freier Arbeitsspeicher', 'st.network': 'Netzwerk', 'st.sta': 'WLAN %1', 'st.ap': 'Eigener Hotspot', 'st.off': 'Offline', 'st.build': 'Build'
    }
  };
  var lang = 'en';

  function t(key) {
    var s = (DICT[lang] && DICT[lang][key]) || DICT.en[key] || key, args = arguments;
    return s.replace(/%(\d)/g, function (m, n) { return args[+n] === undefined ? m : String(args[+n]); });
  }
  function setLang(code) { if (DICT[code]) lang = code; return lang; }

  function humanBytes(n) {
    n = +n || 0;
    if (n < 1024) return n + ' B';
    var units = ['KB', 'MB', 'GB'], i = -1;
    do { n /= 1024; i++; } while (n >= 1024 && i < 2);
    return (n < 10 ? n.toFixed(1) : Math.round(n)) + ' ' + units[i];
  }

  function bookFormat(path) {
    return /\.md\.pbt$/.test(path) ? 'md.pbt' : /\.pbt$/.test(path) ? 'pbt' : /\.md$/.test(path) ? 'md' : 'txt';
  }

  // Case- and typography-folded copy of `s` plus a map back to indices in
  // `s`, matching the classic reader's search (src/web/assets/reader.js).
  var TYPO = { '‘': "'", '’': "'", '‚': "'", '‛': "'", '“': '"', '”': '"', '„': '"', '‟': '"', '‹': '"', '›': '"', '«': '"', '»': '"', '–': '-', '—': '-', '―': '-', '…': '...', '\u00a0': ' ' };
  function fold(s) {
    var n = '', map = [], pend = false;
    for (var i = 0; i < s.length; i++) {
      var tt = TYPO[s[i]] || s[i];
      for (var k = 0; k < tt.length; k++) {
        var ch = tt[k];
        if (ch === ' ' || ch === '\n' || ch === '\r' || ch === '\t') { if (n.length) pend = true; continue; }
        if (pend) { n += ' '; map.push(i); pend = false; }
        var lower = ch.toLowerCase();
        n += lower;
        for (var j = 0; j < lower.length; j++) map.push(i);
      }
    }
    return { n: n, map: map };
  }
  function findAll(raw, query, cache, limit) {
    var q = fold(query).n, hits = [];
    if (!q) return { hits: hits, cache: cache, empty: true, total: 0 };
    cache = cache || fold(raw);
    var at = 0, total = 0;
    for (;;) {
      var p = cache.n.indexOf(q, at);
      if (p < 0) break;
      total++;
      if (!limit || hits.length < limit) hits.push({ start: cache.map[p], end: cache.map[p + q.length - 1] + 1 });
      at = p + q.length;
    }
    return { hits: hits, cache: cache, empty: false, total: total };
  }
  function utf8Offset(raw, index) { return new TextEncoder().encode(raw.slice(0, index)).length; }

  function stemOf(name) { return String(name).replace(/^.*[\\/]/, '').replace(/(\.md)?\.pbt$|\.(txt|text|md|markdown|epub)$/i, ''); }
  function kindOf(name) {
    var n = String(name).toLowerCase();
    if (/\.pbt$/.test(n)) return 'pbt';
    if (/\.epub$/.test(n)) return 'epub';
    if (/\.(md|markdown)$/.test(n)) return 'md';
    if (/\.(txt|text)$/.test(n)) return 'txt';
    return null;
  }
  function decodeText(bytes) {
    try { return new TextDecoder('utf-8', { fatal: true }).decode(bytes); }
    catch (e) { return new TextDecoder('windows-1252').decode(bytes); }
  }
  function fail(code) { var e = new Error(code); e.code = code; return e; }

  // One queued file -> the exact bytes and name to POST to /upload.
  // options: {pack, epubFormat:'md'|'txt', frontMatter (keep it), nameLimit}
  function prepareUpload(name, bytes, options) {
    options = options || {};
    var pb = P.pbt, kind = kindOf(name), stem = stemOf(name), limit = options.nameLimit || 89;
    var info = { source: name, sourceSize: bytes.length, kind: kind };
    if (!kind) return Promise.reject(fail('type'));
    if (kind === 'pbt') {
      return pb.unpack(bytes).then(function () {
        info.name = pb.fileName(stem, /\.md\.pbt$/i.test(name) ? '.md.pbt' : '.pbt', limit);
        info.bytes = bytes; info.size = bytes.length; info.packed = true;
        return info;
      }, function () { throw fail('bad_pbt'); });
    }
    var text = kind === 'epub'
      ? P.epub.parse(bytes, { format: options.epubFormat === 'txt' ? 'txt' : 'md', frontMatter: options.frontMatter, parse: options.parse }).then(function (book) {
          info.title = book.title; info.author = book.author; info.chapters = book.chapters;
          info.markdown = options.epubFormat !== 'txt';
          if (book.title) stem = book.author ? book.title + ' - ' + book.author : book.title;
          return book.text;
        })
      : Promise.resolve().then(function () { info.markdown = kind === 'md'; return decodeText(bytes); });
    return text.then(function (s) {
      var clean = pb.prepare(new TextEncoder().encode(s));
      if (!clean.length) throw fail('empty');
      info.textSize = clean.length;
      info.preview = new TextDecoder().decode(clean.subarray(0, 1600));
      if (!options.pack) {
        info.name = pb.fileName(stem, info.markdown ? '.md' : '.txt', limit);
        info.bytes = clean; info.size = clean.length; info.packed = false;
        return info;
      }
      if (clean.length > pb.MAX) throw fail('too_big');
      return pb.pack(clean).then(function (packed) {
        return pb.unpack(packed).then(function (back) {
          if (back.length !== clean.length || back.some(function (b, i) { return b !== clean[i]; })) throw fail('bad_pbt');
          info.name = pb.fileName(stem, info.markdown ? '.md.pbt' : '.pbt', limit);
          info.bytes = packed; info.size = packed.length; info.packed = true;
          return info;
        });
      });
    });
  }

  // Packs a stored .txt/.md book exactly as downloaded: the device only
  // accepts the swap when the decoded text matches its file byte for byte.
  function packStored(bytes, options) {
    var pb = P.pbt;
    if (!bytes.length) return Promise.reject(fail('empty'));
    if (bytes.length > pb.MAX) return Promise.reject(fail('too_big'));
    return pb.pack(bytes, options).then(function (packed) {
      return pb.unpack(packed, options).then(function (back) {
        if (back.length !== bytes.length || back.some(function (b, i) { return b !== bytes[i]; })) throw fail('bad_pbt');
        return packed;
      });
    });
  }
  // Uncompressed books that fit a container, smallest first.
  function packQueue(books) {
    return books.filter(function (b) { return /^(txt|md)$/.test(bookFormat(b.path)) && b.size > 0 && b.size <= P.pbt.MAX; })
      .sort(function (a, b) { return a.size - b.size || (a.path < b.path ? -1 : 1); });
  }

  P.app = { DICT: DICT, packStored: packStored, packQueue: packQueue, t: t, setLang: setLang, humanBytes: humanBytes, bookFormat: bookFormat, fold: fold, findAll: findAll, utf8Offset: utf8Offset, prepareUpload: prepareUpload, kindOf: kindOf, stemOf: stemOf };
  if (!G.document || !G.document.getElementById('view')) return;

  // ---- DOM -----------------------------------------------------------------
  var doc = G.document, view = doc.getElementById('view');
  var S = { status: null, library: null, bookmarks: null, screensavers: null, settings: null };
  var inflight = {}, ssVer = { single: 1 }, lastReaderPath = '', routeGen = 0;
  var libRefs = null;
  var VIEW_NAMES = ['library', 'reader', 'bookmarks', 'screensavers', 'settings'];
  var PANELS = {};
  var store = { get: function (k, d) { try { var v = localStorage.getItem('pala.' + k); return v === null ? d : JSON.parse(v); } catch (e) { return d; } },
                set: function (k, v) { try { localStorage.setItem('pala.' + k, JSON.stringify(v)); } catch (e) { /* private mode */ } } };

  function h(tag, props) {
    var el = doc.createElement(tag);
    for (var k in props || {}) {
      var v = props[k];
      if (v == null || v === false) continue;
      if (k === 'on') for (var ev in v) el.addEventListener(ev, v[ev]);
      else if (k === 'text') el.textContent = v;
      else if (k in el && k !== 'list' && k !== 'form') el[k] = v;
      else el.setAttribute(k, v === true ? '' : v);
    }
    for (var i = 2; i < arguments.length; i++) add(el, arguments[i]);
    return el;
  }
  VIEW_NAMES.forEach(function (n) {
    PANELS[n] = { name: n, el: h('div', { 'data-panel': n, hidden: true }), rendered: false, dirty: true, key: null };
  });
  function add(el, c) {
    if (c == null || c === false) return;
    if (Array.isArray(c)) c.forEach(function (x) { add(el, x); });
    else el.appendChild(typeof c === 'object' ? c : doc.createTextNode(String(c)));
  }
  function card(title, extra) { return h('section', { className: 'card' }, h('header', null, h('h2', { text: title }), extra), [].slice.call(arguments, 2)); }
  function field(label, control, hint) { return h('div', null, h('label', null, label, control), hint ? h('div', { className: 'hint', text: hint }) : null); }
  function check(label, checked) {
    var box = h('input', { type: 'checkbox', checked: !!checked });
    var row = h('label', { className: 'check' }, box, h('span', { text: label }));
    row.input = box;
    return row;
  }
  function select(options, value) {
    return h('select', null, options.map(function (o) { return h('option', { value: String(o[0]), selected: String(o[0]) === String(value), text: o[1] }); }));
  }

  var toastTimer;
  function toast(msg, isErr) {
    var el = doc.getElementById('toast');
    el.textContent = msg; el.className = 'show' + (isErr ? ' err' : '');
    clearTimeout(toastTimer); toastTimer = setTimeout(function () { el.className = ''; }, 3200);
    if (toastTimer && toastTimer.unref) toastTimer.unref();
  }
  function errorText(e) { return (e && e.code && DICT.en['e.' + e.code] ? t('e.' + e.code) : e && e.message) || t('err.generic'); }

  function api(path, body) {
    var init = body === undefined ? {} : { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) };
    return fetch(path, init).then(function (r) {
      return r.text().then(function (text) {
        var data; try { data = JSON.parse(text); } catch (e) { data = { ok: r.ok, error: text }; }
        if (!r.ok || data.ok === false) { var err = new Error(data.error || ('HTTP ' + r.status)); err.status = r.status; throw err; }
        return data;
      });
    }, function () { throw new Error(t('err.network')); });
  }
  function act(promise, okText) {
    return promise.then(function (d) { if (okText) toast(okText); return d; }, function (e) { toast(errorText(e), true); throw e; });
  }

  function postFile(url, name, bytes, onProgress) {
    return new Promise(function (resolve, reject) {
      var x = new XMLHttpRequest(), form = new FormData();
      form.append('file', new Blob([bytes], { type: 'application/octet-stream' }), name);
      x.open('POST', url);
      x.upload.onprogress = function (e) { if (e.lengthComputable && onProgress) onProgress(e.loaded / e.total); };
      x.onload = function () {
        if (x.status < 300) return resolve(x.responseText);
        var msg = x.responseText, code = null;
        try { var data = JSON.parse(msg); msg = data.error || msg; code = data.code; } catch (e) { /* plain text error */ }
        var err = new Error(msg || 'HTTP ' + x.status);
        err.code = code; err.status = x.status;
        reject(err);
      };
      x.onerror = function () { reject(new Error(t('err.network'))); };
      x.send(form);
    });
  }

  function verFor(key) { return ssVer[key] || 1; }
  function bumpVer(key) { ssVer[key] = verFor(key) + 1; }
  function fetchOnce(key, fn) {
    if (inflight[key]) return inflight[key];
    var p = Promise.resolve().then(fn).then(function (r) { delete inflight[key]; return r; }, function (e) { delete inflight[key]; throw e; });
    inflight[key] = p;
    return p;
  }
  function updateSub() {
    if (!S.status) return;
    doc.getElementById('sub').textContent = t('firmware') + ' ' + S.status.firmware + ' · ' +
      t('storage.free', humanBytes(S.status.storage.free), humanBytes(S.status.storage.total));
  }
  function setLibraryData(lib) {
    lib.books.forEach(function (b) { b._fold = fold(b.name + ' ' + b.folder).n; });
    S.library = lib;
  }
  function refresh() {
    return fetchOnce('bootstrap', function () {
      return api('/api/bootstrap').then(function (r) {
        S.status = r.status; setLibraryData(r.library); updateSub();
        return r;
      });
    });
  }
  function markDirty() {
    var names = arguments.length ? arguments : VIEW_NAMES;
    [].forEach.call(names, function (name) { if (PANELS[name]) PANELS[name].dirty = true; });
  }
  function invalidateLibraryData() {
    S.bookmarks = null;
    markDirty('library', 'reader', 'bookmarks');
  }
  function bookById(id) {
    return S.library ? S.library.books.filter(function (b) { return String(b.id) === String(id); })[0] || null : null;
  }
  function bookByPath(path) {
    return S.library ? S.library.books.filter(function (b) { return b.path === path; })[0] || null : null;
  }

  function translateChrome() {
    doc.documentElement.lang = lang;
    [].forEach.call(doc.querySelectorAll('[data-t]'), function (el) { el.textContent = t(el.getAttribute('data-t')); });
    [].forEach.call(doc.querySelectorAll('[data-lang]'), function (b) { b.setAttribute('aria-pressed', String(b.getAttribute('data-lang') === lang)); });
    applyTheme(store.get('theme', null));
    updateSub();
  }
  function systemTheme() {
    return typeof G.matchMedia === 'function' && G.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light';
  }
  function currentTheme() { return store.get('theme', null) || systemTheme(); }
  function applyTheme(tMode) {
    if (tMode) doc.documentElement.setAttribute('data-theme', tMode);
    var isDark = (tMode || systemTheme()) === 'dark';
    var btn = doc.getElementById('themeBtn');
    if (btn) {
      btn.textContent = t(isDark ? 'theme.light' : 'theme.dark');
      btn.setAttribute('aria-pressed', String(isDark));
    }
  }

  // ---- Library -------------------------------------------------------------
  var queue = [], activeFolder = '*', showUploadOpts = false, showNewFolder = false;
  function canConvert() { return typeof CompressionStream === 'function' && typeof DecompressionStream === 'function'; }
  function canToggleFormat(path, limit) {
    var fmt = bookFormat(path);
    var targetExt = /pbt$/.test(fmt) ? (fmt === 'md.pbt' ? '.pbt' : '.md.pbt') : (fmt === 'md' ? '.txt' : '.md');
    var stem = path.replace(/(\.md)?\.pbt$|\.(txt|md)$/i, '');
    return P.pbt.utf8Length(stem + targetExt) < limit;
  }

  function libraryView() {
    var commandWrap = h('div', null, uploadStrip());
    var foldersWrap = h('div', null);
    var booksWrap = h('div', null);
    libRefs = { commandWrap: commandWrap, foldersWrap: foldersWrap, booksWrap: booksWrap };
    renderFolderAndBooks();
    return [commandWrap, foldersWrap, booksWrap];
  }
  function renderFolderAndBooks() {
    if (!libRefs) return;
    if (activeFolder !== '*' && activeFolder !== '' && !S.library.folders.some(function (f) { return f.path === activeFolder; })) {
      activeFolder = '*';
    }
    libRefs.foldersWrap.textContent = ''; libRefs.foldersWrap.appendChild(foldersBar());
    libRefs.booksWrap.textContent = ''; libRefs.booksWrap.appendChild(booksCard());
  }
  function syncLibraryCards() {
    if (!PANELS.library.rendered || PANELS.library.el.hidden || !libRefs) { markDirty('library'); return; }
    if (libRefs.refreshStrip) libRefs.refreshStrip();
    renderFolderAndBooks();
    PANELS.library.dirty = false;
  }

  function uploadStrip() {
    var input = h('input', { type: 'file', multiple: true, accept: '.epub,.txt,.text,.md,.markdown,.pbt' });
    var choose = h('label', { className: 'btn small' }, input, t('add.choose'));
    var pack = check(t('add.pack'), store.get('pack', true));
    var asTxt = store.get('epubTxt', false);
    var epubSel = select([['md', t('add.md')], ['txt', t('add.txt')]], asTxt ? 'txt' : 'md');
    var skipFront = check(t('add.frontMatter'), store.get('skipFront', true));
    skipFront.input.addEventListener('change', function () { store.set('skipFront', skipFront.input.checked); });
    var optsBadge = h('span', { className: 'meta' });
    var optsBtn = h('button', { type: 'button', className: 'ghost small', text: t('add.options'), 'aria-expanded': String(showUploadOpts) });
    var drawer = h('div', { className: 'opt-drawer', hidden: !showUploadOpts },
      h('p', { className: 'meta', text: t('add.drop') }),
      pack, h('div', { className: 'hint', text: t('add.packHint') }),
      h('div', { className: 'row', style: 'margin-top:8px' }, h('label', { style: 'margin:0', text: t('add.epubAs') }), epubSel), skipFront);
    optsBtn.addEventListener('click', function () {
      showUploadOpts = !showUploadOpts;
      drawer.hidden = !showUploadOpts;
      optsBtn.setAttribute('aria-expanded', String(showUploadOpts));
    });

    var list = h('ul', { className: 'list queue' }), go = h('button', { type: 'button', className: 'small' }), clear = h('button', { type: 'button', className: 'ghost small', text: t('add.clear') });
    var queueWrap = h('div', { className: 'queue-wrap', hidden: true }, list, h('div', { className: 'row end', style: 'margin-top:8px' }, clear, go));
    function updateBadge() {
      optsBadge.textContent = (pack.input.checked ? 'PBT1' : 'RAW') + ' / ' + epubSel.value.toUpperCase();
    }
    pack.input.addEventListener('change', function () { store.set('pack', pack.input.checked); updateBadge(); });
    epubSel.addEventListener('change', function () { store.set('epubTxt', epubSel.value === 'txt'); updateBadge(); });
    updateBadge();

    var statTitle = h('b'), statMeta = h('span', { className: 'meta' }), meterFill = h('i'), statCounts = h('div', { className: 'meta' });
    function refreshStrip() {
      var st = S.status, lib = S.library, used = st.storage.total ? st.storage.used / st.storage.total : 0;
      statTitle.textContent = t('storage');
      statMeta.textContent = t('storage.free', humanBytes(st.storage.free), humanBytes(st.storage.total));
      if (meterFill.style) meterFill.style.width = Math.round(used * 100) + '%';
      statCounts.textContent = lib.books.length + '/' + st.limits.books + ' ' + t('books').toLowerCase() + ' · ' +
        lib.folders.length + '/' + st.limits.folders + ' ' + t('folders').toLowerCase();
    }
    if (libRefs) libRefs.refreshStrip = refreshStrip;
    refreshStrip();

    function draw() {
      list.textContent = '';
      queue.forEach(function (job) { list.appendChild(jobRow(job, draw)); });
      queueWrap.hidden = queue.length === 0;
      var ready = queue.filter(function (j) { return j.state === 'ready'; }).length;
      go.textContent = t('add.upload', ready); go.disabled = !ready || queue.some(function (j) { return j.state === 'uploading'; });
    }
    function addFiles(files) {
      if (!canConvert()) { toast(t('e.old_browser'), true); return; }
      [].forEach.call(files, function (file) {
        var job = { file: file, state: 'converting' };
        queue.push(job);
        file.arrayBuffer().then(function (buf) {
          return prepareUpload(file.name, new Uint8Array(buf), { pack: pack.input.checked, epubFormat: epubSel.value, frontMatter: !skipFront.input.checked, nameLimit: S.status.limits.uploadName });
        }).then(function (info) {
          job.info = info;
          var taken = S.library.books.some(function (b) { return b.path === '/books/' + info.name; });
          job.state = taken ? 'error' : 'ready';
          if (taken) job.error = t('q.exists');
        }, function (e) { job.state = 'error'; job.error = errorText(e); }).then(draw);
      });
      draw();
    }
    input.addEventListener('change', function () { addFiles(input.files); input.value = ''; });
    clear.addEventListener('click', function () { queue = queue.filter(function (j) { return j.state !== 'done' && j.state !== 'error'; }); draw(); });
    go.addEventListener('click', function () {
      var jobs = queue.filter(function (j) { return j.state === 'ready'; }), chain = Promise.resolve();
      var free = S.status.storage.free, uploaded = 0;
      jobs.forEach(function (job) {
        chain = chain.then(function () {
          if (job.info.size + 8192 > free) { job.state = 'error'; job.error = t('e.full'); draw(); return; }
          job.state = 'uploading'; job.progress = 0; draw();
          return postFile('/upload', job.info.name, job.info.bytes, function (p) {
            job.progress = p;
            if (job._elStatus) job._elStatus.textContent = t('q.uploading', Math.round(p * 100));
            if (job._elBar && job._elBar.style) job._elBar.style.width = Math.round(p * 100) + '%';
          }).then(function () {
            job.state = 'done'; uploaded++; free = Math.max(0, free - job.info.size);
          }, function (e) { job.state = 'error'; job.error = errorText(e); }).then(draw, draw);
        });
      });
      chain.then(function () {
        if (!uploaded) return;
        invalidateLibraryData();
        return refresh().then(syncLibraryCards, syncLibraryCards);
      });
    });

    var strip = h('section', { className: 'strip' },
      h('div', { className: 'strip-top' },
        h('div', null,
          h('div', { className: 'strip-stats' }, statTitle, statMeta),
          h('div', { className: 'meter' }, meterFill),
          h('div', { className: 'row', style: 'justify-content:space-between' }, statCounts, optsBadge)),
        h('div', { className: 'strip-actions' }, choose, optsBtn)),
      drawer, queueWrap);
    strip.addEventListener('dragover', function (e) { e.preventDefault(); strip.classList.add('over'); });
    strip.addEventListener('dragleave', function (e) {
      if (!e.relatedTarget || (strip.contains && !strip.contains(e.relatedTarget))) strip.classList.remove('over');
    });
    strip.addEventListener('drop', function (e) { e.preventDefault(); strip.classList.remove('over'); addFiles(e.dataTransfer.files); });
    draw();
    return strip;
  }

  function jobRow(job, redraw) {
    var info = job.info, meta = [], state, barFill = null;
    if (info) {
      if (info.title) meta.push(info.title + (info.author ? ' · ' + t('q.by', info.author) : ''));
      if (info.chapters) meta.push(t('q.chapters', info.chapters));
      if (info.textSize) meta.push(t('q.savings', humanBytes(info.sourceSize), humanBytes(info.size), Math.max(0, Math.round(100 - info.size * 100 / info.sourceSize)) + '%'));
    }
    if (job.state === 'converting') state = h('span', { className: 'st', text: t('q.converting') });
    else if (job.state === 'ready') state = h('span', { className: 'st', text: t('q.ready') });
    else if (job.state === 'uploading') state = h('span', { className: 'st', text: t('q.uploading', Math.round((job.progress || 0) * 100)) });
    else if (job.state === 'done') state = h('span', { className: 'st ok', text: t('q.done') });
    else state = h('span', { className: 'st err', text: job.error });
    job._elStatus = state;
    if (job.state === 'uploading') barFill = h('i', { style: 'width:' + Math.round((job.progress || 0) * 100) + '%' });
    job._elBar = barFill;
    var peek = null, toggle = null;
    if (info && info.preview && job.state !== 'done') {
      toggle = h('button', { type: 'button', className: 'ghost small', text: t('q.preview'), on: { click: function () { job.open = !job.open; redraw(); } } });
      if (job.open) peek = h('pre', { className: 'peek', text: info.preview });
    }
    var remove = job.state === 'uploading' ? null : h('button', { type: 'button', className: 'ghost small', text: t('q.remove'),
      on: { click: function () { queue.splice(queue.indexOf(job), 1); redraw(); } } });
    return h('li', null, h('div', { className: 'row' },
      h('div', { className: 'grow' }, h('b', { text: info ? info.name : job.file.name }), ' ',
        info ? h('span', { className: 'badge' + (info.packed ? ' solid' : ''), text: bookFormat(info.name) }) : null,
        h('div', { className: 'meta', text: meta.join(' · ') }), state,
        barFill ? h('div', { className: 'bar' }, barFill) : null),
      toggle, remove), peek);
  }

  function foldersBar() {
    var folders = S.library.folders;
    var bar = h('div', { className: 'folder-bar' });
    function chip(label, value, canDelete, fObj) {
      var btn = h('button', { type: 'button', className: 'chip', 'aria-pressed': String(activeFolder === value), text: label,
        on: { click: function () { activeFolder = value; renderFolderAndBooks(); } } });
      if (!canDelete) return h('span', { className: 'chip-group' }, btn);
      var del = h('button', { type: 'button', className: 'chip-del', title: t('delete'), text: '×',
        on: { click: function () {
          if (!confirm(t('confirm.delete', fObj.name))) return;
          act(api('/api/folders/delete', { folder: fObj.path }), t('book.deleted')).then(function () {
            if (activeFolder === fObj.path) activeFolder = '*';
            invalidateLibraryData();
            return refresh().then(syncLibraryCards, syncLibraryCards);
          }, function () {});
        } } });
      return h('span', { className: 'chip-group' }, btn, del);
    }
    bar.appendChild(chip(t('folder.all'), '*', false));
    if (folders.length) {
      bar.appendChild(chip(t('folder.root'), '', false));
      folders.forEach(function (f) { bar.appendChild(chip(f.name, f.path, true, f)); });
    }

    var form = h('div', { className: 'folder-form', hidden: !showNewFolder });
    var name = h('input', { type: 'text', maxLength: S.status.limits.folderPath, placeholder: t('folder.new'), className: 'grow' });
    var create = h('button', { type: 'button', className: 'small', text: t('folder.create'), on: { click: function () {
      if (!name.value.trim()) return;
      act(api('/api/folders', { folder: name.value }), t('saved')).then(function () {
        showNewFolder = false;
        invalidateLibraryData();
        return refresh().then(syncLibraryCards, syncLibraryCards);
      }, function () {});
    } } });
    add(form, [name, create, h('span', { className: 'hint', text: t('folder.hint') })]);
    bar.appendChild(h('button', { type: 'button', className: 'ghost small', text: '+ ' + t('folder.new'), 'aria-expanded': String(showNewFolder),
      on: { click: function (e) {
        showNewFolder = !showNewFolder;
        form.hidden = !showNewFolder;
        e.currentTarget.setAttribute('aria-expanded', String(showNewFolder));
      } } }));
    return h('div', null, bar, form);
  }

  function booksCard() {
    var books = S.library.books, filter = h('input', { type: 'search', placeholder: t('book.filter') }), list = h('ul', { className: 'books-list' });
    var countBadge = h('span', { className: 'meta' });
    function draw() {
      var q = fold(filter.value).n;
      list.textContent = '';
      var matched = books.filter(function (b) {
        if (activeFolder !== '*' && b.folder !== activeFolder) return false;
        return !q || (b._fold || fold(b.name + ' ' + b.folder).n).indexOf(q) >= 0;
      });
      countBadge.textContent = matched.length + (matched.length !== books.length ? ' / ' + books.length : '') + ' ' + t('books').toLowerCase();
      if (!matched.length) {
        list.appendChild(h('li', { style: 'padding:14px' }, h('p', { className: 'muted', text: t('book.none') })));
        return;
      }
      matched.forEach(function (b) { list.appendChild(bookRow(b, list)); });
    }
    filter.addEventListener('input', draw);
    draw();
    var todo = canConvert() ? packQueue(books) : [], status = h('div', { className: 'hint' });
    var packAll = todo.length ? h('button', { type: 'button', className: 'ghost small', text: t('book.packAll', todo.length), on: { click: function () {
      packAll.disabled = true;
      var done = 0, freed = 0, chain = Promise.resolve();
      todo.forEach(function (b, i) {
        chain = chain.then(function () {
          status.textContent = t('book.packing', i + 1, todo.length, b.name);
          return packBook(b, function (p) { status.textContent = t('book.packing', i + 1, todo.length, b.name) + ' ' + Math.round(p * 100) + '%'; })
            .then(function (r) {
              done++; freed += Math.max(0, b.size - r.size);
              if (r && r.path) {
                if (lastReaderPath === b.path) lastReaderPath = r.path;
                if (textCache.id === b.path) textCache.id = r.path;
              }
            }, function (e) { toast(b.name + ': ' + errorText(e), true); });
        });
      });
      chain.then(function () {
        toast(t('book.packed', done, humanBytes(freed)));
        invalidateLibraryData();
        return refresh().then(syncLibraryCards, syncLibraryCards);
      });
    } } }) : null;

    var head = books.length ? h('div', { className: 'books-head' },
      h('span', { text: t('book.col.book') }), h('span', { text: t('book.col.folder') }), h('span', { text: t('book.col.format') }),
      h('span', { text: t('book.col.size') }), h('span', { text: t('book.col.page') }), h('span')) : null;
    var toolbar = h('div', { className: 'books-toolbar' },
      h('div', { className: 'row' }, h('h2', { text: t('books') }), countBadge, packAll),
      books.length > 6 ? h('div', { className: 'search-wrap' }, filter) : null);
    var packNote = packAll ? h('div', { style: 'padding:0 14px 8px;border-bottom:1px solid var(--hair)' }, status, h('div', { className: 'hint', text: t('book.packHint') })) : null;
    return h('section', { className: 'box books-box' }, toolbar, packNote, head, list);
  }

  function packBook(book, onProgress) {
    return fetch('/download-book?path=' + encodeURIComponent(book.path)).then(function (r) {
      if (!r.ok) throw new Error('HTTP ' + r.status);
      return r.arrayBuffer();
    }).then(function (buf) {
      return packStored(new Uint8Array(buf));
    }).then(function (packed) {
      var name = book.path.replace(/^.*\//, '').replace(/\.(txt|md)$/, function (m, e) { return e === 'md' ? '.md.pbt' : '.pbt'; });
      return postFile('/api/books/repack?path=' + encodeURIComponent(book.path), name, packed, onProgress);
    }).then(function (text) { return JSON.parse(text); });
  }

  function syncBookRename(oldPath, newPath) {
    if (lastReaderPath === oldPath) lastReaderPath = newPath || '';
    if (textCache.id === oldPath) {
      if (newPath) textCache.id = newPath;
      else textCache = { id: null, raw: '', folded: null, bytes: null };
    }
  }

  function bookRow(b, listEl) {
    var format = bookFormat(b.path), md = format === 'md' || format === 'md.pbt';
    var folders = [['', t('folder.root')]].concat(S.library.folders.map(function (f) { return [f.path, f.name]; }));
    var move = select(folders, b.folder);
    function run(path, body, ok, keepBytes) {
      act(api(path, body), ok).then(function (res) {
        syncBookRename(b.path, keepBytes && res && res.path ? res.path : null);
        invalidateLibraryData();
        return refresh().then(syncLibraryCards, syncLibraryCards);
      }, function () {});
    }
    move.addEventListener('change', function () {
      run('/api/books/move', { path: b.path, folder: move.value }, t('book.moved'), true);
    });
    var packed = /pbt/.test(format), badgeCls = 'badge' + (packed ? ' solid' : '');
    var more = h('details', { className: 'ek-more' },
      h('summary', { text: t('book.more'), 'aria-label': t('book.more') }),
      h('div', { className: 'more-menu' },
        h('a', { className: 'btn ghost small', href: '/download-book?path=' + encodeURIComponent(b.path), download: '', text: t('download') }),
        canToggleFormat(b.path, S.status.limits.fileName) ? h('button', { type: 'button', className: 'ghost small', text: md ? t('book.asTxt') : t('book.asMd'),
          on: { click: function () { run('/api/books/format', { path: b.path, format: md ? 'txt' : 'md' }, t('saved'), true); } } }) : null,
        h('div', null, h('label', { text: t('book.move') }), move),
        h('button', { type: 'button', className: 'danger small', text: t('delete'),
          on: { click: function () { if (confirm(t('confirm.delete', b.name))) run('/api/books/delete', { path: b.path }, t('book.deleted'), false); } } })));
    more.addEventListener('toggle', function () {
      if (more.open && listEl && listEl.querySelectorAll) {
        [].forEach.call(listEl.querySelectorAll('details.ek-more[open]'), function (d) { if (d !== more) d.open = false; });
      }
    });
    var packBtn = /^(txt|md)$/.test(format) && canConvert() && b.size <= P.pbt.MAX ? h('button', { type: 'button', className: 'ghost small', text: t('book.pack'),
      on: { click: function (e) {
        e.target.disabled = true;
        act(packBook(b, function (p) { e.target.textContent = t('book.pack') + ' ' + Math.round(p * 100) + '%'; }), t('saved'))
          .then(function (r) { syncBookRename(b.path, r && r.path); invalidateLibraryData(); }, function () {})
          .then(function () { return refresh(); }).then(syncLibraryCards, syncLibraryCards);
      } } }) : null;

    return h('li', { className: 'book-row' },
      h('div', { className: 'book-title' }, h('b', { text: b.name }), h('span', { className: badgeCls + ' book-fmt-mobile', text: format }),
        h('div', { className: 'book-sub-mobile', text: (b.folder || t('folder.root')) + ' · ' + humanBytes(b.size) + ' · ' + t('book.page', b.page) })),
      h('span', { className: 'book-cell', text: b.folder || t('folder.root') }),
      h('span', { className: 'book-cell' }, h('span', { className: badgeCls, text: format })),
      h('span', { className: 'book-cell', text: humanBytes(b.size) }),
      h('span', { className: 'book-cell', text: 'p.' + b.page }),
      h('div', { className: 'book-acts' },
        h('a', { className: 'btn small', href: '#reader/' + b.id, text: t('book.read') }),
        packBtn, more));
  }

  // ---- Reader search & jump ------------------------------------------------
  var textCache = { id: null, raw: '', folded: null, bytes: null };
  function loadText(book) {
    if (textCache.id === book.path) return Promise.resolve(textCache);
    return fetchOnce('text:' + book.path, function () {
      var packed = /\.pbt$/i.test(book.path) && canConvert();
      var url = (packed ? '/download-book?path=' : '/readbook-text?path=') + encodeURIComponent(book.path);
      return fetch(url).then(function (r) {
        if (!r.ok) throw new Error('HTTP ' + r.status);
        return r.arrayBuffer();
      }).then(function (buf) {
        var rawBytes = new Uint8Array(buf);
        return packed ? P.pbt.unpack(rawBytes) : rawBytes;
      }).then(function (bytes) {
        textCache = { id: book.path, bytes: bytes, raw: new TextDecoder().decode(bytes), folded: null };
        return textCache;
      });
    });
  }

  function readerView(bookPathKey) {
    var books = S.library.books, book = bookPathKey ? bookByPath(bookPathKey) : null;
    var pick = select([['', t('read.choose')]].concat(books.map(function (b) { return [b.id, b.name]; })), book ? book.id : '');
    pick.addEventListener('change', function () {
      var chosen = pick.value === '' ? null : bookById(pick.value);
      lastReaderPath = chosen ? chosen.path : '';
      location.hash = pick.value === '' ? 'reader' : 'reader/' + pick.value;
    });
    if (!book) return [card(t('nav.reader'), null, pick)];
    var currentMeta = h('p', { className: 'meta', text: t('read.current', book.page) });
    var status = h('p', { className: 'meta', text: t('loading') }), query = h('input', { type: 'search', placeholder: t('read.find') });
    var hits = h('div', { className: 'hits' }), excerpt = h('div', { className: 'excerpt', hidden: true });
    var jump = h('button', { type: 'button', disabled: true, text: t('read.jump') }), page = h('input', { type: 'number', min: 1, value: book.page, style: 'max-width:92px' });
    var found = [], current = -1;
    function showHit(i) {
      current = i;
      [].forEach.call(hits.children, function (b, n) { if (n === i) b.setAttribute('aria-current', 'true'); else b.removeAttribute('aria-current'); });
      loadText(book).then(function (c) {
        if (current !== i) return;
        var hit = found[i], raw = c.raw, from = Math.max(0, hit.start - 500), to = Math.min(raw.length, hit.end + 700);
        excerpt.hidden = false; excerpt.textContent = '';
        add(excerpt, [from ? '…' : '', raw.slice(from, hit.start), h('mark', { text: raw.slice(hit.start, hit.end) }), raw.slice(hit.end, to), to < raw.length ? '…' : '']);
        jump.disabled = false;
      }, function (e) { toast(errorText(e), true); });
    }
    function search() {
      loadText(book).then(function (c) {
        var r = findAll(c.raw, query.value, c.folded, 300);
        c.folded = r.cache; found = r.hits; hits.textContent = ''; excerpt.hidden = true; jump.disabled = true;
        if (r.empty) return;
        status.textContent = r.total ? t('read.hits', r.total) + (r.total > found.length ? ' · ' + t('read.more', found.length) : '') : t('read.none');
        found.forEach(function (hit, i) {
          var raw = c.raw, a = Math.max(0, hit.start - 60), z = Math.min(raw.length, hit.end + 80);
          hits.appendChild(h('button', { type: 'button', on: { click: function () { showHit(i); } } },
            (a ? '…' : '') + raw.slice(a, hit.start).replace(/\s+/g, ' '), h('mark', { text: raw.slice(hit.start, hit.end) }), raw.slice(hit.end, z).replace(/\s+/g, ' ') + '…'));
        });
        if (found.length) showHit(0);
      }, function (e) { status.textContent = errorText(e); });
    }
    query.addEventListener('keydown', function (e) { if (e.key === 'Enter') { e.preventDefault(); search(); } });
    jump.addEventListener('click', function () {
      if (current < 0) return;
      loadText(book).then(function (c) {
        var offset = utf8Offset(c.raw, found[current].start);
        return act(api('/api/books/jump', { path: book.path, offset: offset }), t('read.jumped', offset)).then(function () {
          book.offset = offset;
          markDirty('library');
        });
      }).catch(function () {});
    });
    var goPage = h('button', { type: 'button', className: 'ghost', text: t('read.page'), on: { click: function () {
      var n = parseInt(page.value, 10);
      if (n > 0) act(api('/api/books/jump', { path: book.path, page: n }), t('read.pageSet', n)).then(function () {
        book.page = n;
        currentMeta.textContent = t('read.current', n);
        markDirty('library');
      }, function () {});
    } } });
    loadText(book).then(function (c) { status.textContent = t('read.loaded', humanBytes(c.bytes.length)); }, function (e) { status.textContent = errorText(e); });
    return [card(t('nav.reader'), h('span', { className: 'badge', text: bookFormat(book.path) }), pick, currentMeta,
      h('div', { className: 'row', style: 'margin-top:8px' }, h('div', { className: 'grow' }, query), h('button', { type: 'button', text: t('read.go'), on: { click: search } })),
      status, h('div', { className: 'reader-split' }, hits, excerpt), h('div', { className: 'reader-foot' }, jump, h('div', { className: 'row' }, page, goPage)))];
  }

  // ---- Bookmarks -----------------------------------------------------------
  function renderBookmarks(target, data) {
    target.textContent = '';
    if (!data.books.length) { target.appendChild(card(t('nav.bookmarks'), null, h('p', { className: 'muted', text: t('bm.none') }))); return; }
    data.books.forEach(function (book) {
      var item = bookByPath(book.path) || book;
      target.appendChild(card(book.name, h('a', { className: 'btn ghost small', href: '/exportbm?book=' + book.id, text: t('bm.export') }),
        h('ul', { className: 'list' }, book.bookmarks.map(function (m) {
          var peek = h('div', { className: 'excerpt', hidden: true });
          return h('li', null, h('div', { className: 'row' },
            h('div', { className: 'grow' }, h('span', { className: 'badge', text: t('bm.page', m.page) }), ' ', m.label || ''),
            h('button', { type: 'button', className: 'ghost small', text: t('bm.show'), on: { click: function () {
              if (!peek.hidden) { peek.hidden = true; return; }
              loadText(item).then(function (c) {
                peek.textContent = new TextDecoder().decode(c.bytes.subarray(m.offset, m.offset + 900)).replace(/^\uFFFD+/, '');
                peek.hidden = false;
              }, function (e) { toast(errorText(e), true); });
            } } }),
            h('button', { type: 'button', className: 'danger small', text: t('delete'), on: { click: function () {
              if (!confirm(t('confirm.delete', m.label || t('bm.page', m.page)))) return;
              act(api('/api/bookmarks/delete', { path: book.path, ref: m.ref }), t('book.deleted')).then(function () {
                book.bookmarks = book.bookmarks.filter(function (x) { return x !== m; }).map(function (x, idx) {
                  x.index = idx;
                  var dot = x.ref ? x.ref.indexOf('.') : -1;
                  if (dot > 0) x.ref = String(idx) + x.ref.slice(dot);
                  return x;
                });
                S.bookmarks.books = S.bookmarks.books.filter(function (b) { return b.bookmarks.length > 0; });
                markDirty('bookmarks');
                route();
              }, function () {});
            } } })), peek);
        }))));
    });
  }
  function bookmarksView(panel, gen) {
    if (S.bookmarks) {
      renderBookmarks(panel.el, S.bookmarks);
      panel.rendered = true; panel.dirty = false; panel.key = null;
      return;
    }
    if (!panel.rendered) renderPanelSync(panel, [h('p', { className: 'muted', text: t('loading') })], null);
    fetchOnce('bookmarks', function () {
      return api('/api/bookmarks').then(function (data) { S.bookmarks = data; return data; });
    }).then(function (data) {
      if (gen !== routeGen) return;
      renderBookmarks(panel.el, data);
      panel.rendered = true; panel.dirty = false;
    }, function (e) {
      if (gen !== routeGen) return;
      panel.el.textContent = errorText(e);
      panel.dirty = true;
    });
  }

  // ---- Screensavers --------------------------------------------------------
  var D = P.dither, ed = { pic: null, rotate: 0, zoom: 100, panX: 0, panY: 0, mode: 'fit', brightness: 0, contrast: 0, threshold: 128, method: 'floyd', invert: false, bits: null };
  var thumbQueue = [], thumbActive = 0, thumbRunId = 0;
  function resetThumbs() {
    thumbRunId++;
    thumbQueue.forEach(function (item) { if (item.timer) clearTimeout(item.timer); });
    thumbQueue = []; thumbActive = 0;
  }
  function pumpThumbs() {
    while (thumbActive < 2 && thumbQueue.length) {
      (function (item) {
        if (item.runId !== thumbRunId) return;
        thumbActive++;
        var done = false;
        function finish() {
          if (done) return;
          done = true;
          if (item.timer) clearTimeout(item.timer);
          thumbActive--;
          pumpThumbs();
        }
        item.img.addEventListener('load', finish);
        item.img.addEventListener('error', finish);
        item.timer = setTimeout(finish, 3000);
        if (item.timer && item.timer.unref) item.timer.unref();
        item.img.src = item.url;
        if (item.img.complete) finish();
      })(thumbQueue.shift());
    }
  }
  function thumbImg(url, alt, lazy) {
    var props = { alt: alt };
    if (lazy) props.loading = 'lazy';
    var img = h('img', props);
    thumbQueue.push({ img: img, url: url, runId: thumbRunId, timer: null });
    return img;
  }

  function screensaversView(panel, gen) {
    function mount(ss) {
      var statusWrap = h('div', null), edHandle;
      function drawStatus(nextSs) {
        resetThumbs();
        statusWrap.textContent = '';
        add(statusWrap, [modeCard(nextSs, drawStatus), slotsCard(nextSs, drawStatus)]);
        pumpThumbs();
        if (edHandle) edHandle.updateDest(nextSs);
      }
      edHandle = editorCard(ss, drawStatus);
      panel.el.textContent = '';
      add(panel.el, [edHandle.el, statusWrap]);
      drawStatus(ss);
      panel.rendered = true; panel.dirty = false; panel.key = null;
    }
    if (S.screensavers) { mount(S.screensavers); return; }
    if (!panel.rendered) renderPanelSync(panel, [h('p', { className: 'muted', text: t('loading') })], null);
    fetchOnce('screensavers', function () {
      return api('/api/screensavers').then(function (ss) { S.screensavers = ss; return ss; });
    }).then(function (ss) {
      if (gen !== routeGen) return;
      mount(ss);
    }, function (e) {
      if (gen !== routeGen) return;
      panel.el.textContent = errorText(e);
      panel.dirty = true;
    });
  }

  function editorCard(ss, onUpdated) {
    var preview = h('canvas', { className: 'eink', width: D.W, height: D.H }), ctx = preview.getContext('2d');
    var work = h('canvas', { width: D.W, height: D.H }), wctx = work.getContext('2d', { willReadFrequently: true });
    var file = h('input', { type: 'file', accept: 'image/*,.bin' });
    var sliders = {}, readouts = {};
    function slider(labelText, key, min, max, suffix) {
      var input = h('input', { type: 'range', min: min, max: max, value: ed[key] });
      var val = h('span', { className: 'meta', text: ed[key] + (suffix || '') });
      input.addEventListener('input', function () { ed[key] = +input.value; val.textContent = ed[key] + (suffix || ''); render(); });
      sliders[key] = input;
      readouts[key] = { el: val, suffix: suffix || '' };
      return h('div', null, h('div', { className: 'slider-head' }, h('label', { style: 'margin:0', text: labelText }), val), input);
    }
    var ctrlZoom = slider(t('ss.zoom'), 'zoom', 10, 400, '%');
    var ctrlPanX = slider(t('ss.panX'), 'panX', -250, 250, '');
    var ctrlPanY = slider(t('ss.panY'), 'panY', -180, 180, '');
    var ctrlBr = slider(t('ss.brightness'), 'brightness', -100, 100, '');
    var ctrlCo = slider(t('ss.contrast'), 'contrast', -100, 100, '');
    var ctrlTh = slider(t('ss.threshold'), 'threshold', 1, 254, '');
    var method = select([['floyd', t('ss.floyd')], ['threshold', t('ss.thresholdOnly')]], ed.method);
    var fit = select([['fit', t('ss.fit')], ['fill', t('ss.fill')]], ed.mode), invert = check(t('ss.invert'), ed.invert);
    method.addEventListener('change', function () { ed.method = method.value; render(); });
    fit.addEventListener('change', function () { ed.mode = fit.value; render(); });
    invert.input.addEventListener('change', function () { ed.invert = invert.input.checked; render(); });
    function buildDestOpts(nextSs) {
      return [['auto', nextSs.nextFree >= 0 ? t('ss.auto') + ' (' + t('ss.slot', nextSs.nextFree) + ')' : t('ss.full')], ['single', t('ss.single')]]
        .concat(nextSs.slots.map(function (s) { return [s.slot, t('ss.slot', s.slot) + (s.populated ? ' ✕' : '')]; }));
    }
    var dest = select(buildDestOpts(ss), ss.nextFree >= 0 ? 'auto' : 'single');
    function updateDest(nextSs) {
      var prev = dest.value;
      dest.textContent = '';
      buildDestOpts(nextSs).forEach(function (o) { dest.appendChild(h('option', { value: String(o[0]), text: o[1] })); });
      if (prev === 'single' || (prev !== 'auto' && nextSs.slots.some(function (s) { return String(s.slot) === prev; }))) dest.value = prev;
      else dest.value = nextSs.nextFree >= 0 ? 'auto' : 'single';
    }
    function sync() {
      for (var k in sliders) {
        sliders[k].value = ed[k];
        readouts[k].el.textContent = ed[k] + readouts[k].suffix;
      }
    }
    function render() {
      if (!wctx || !ctx) return;
      wctx.fillStyle = '#fff'; wctx.fillRect(0, 0, D.W, D.H);
      if (ed.pic) {
        var p = D.place(ed.pic.width, ed.pic.height, ed);
        wctx.save(); wctx.translate(p.cx, p.cy); wctx.rotate(p.angle);
        wctx.imageSmoothingQuality = 'high'; wctx.drawImage(ed.pic, -p.w / 2, -p.h / 2, p.w, p.h); wctx.restore();
      }
      var levels = D.grey(wctx.getImageData(0, 0, D.W, D.H).data, ed);
      ed.bits = D.dither(levels, ed.method, ed.threshold, ed.invert);
      var img = ctx.createImageData(D.W, D.H); img.data.set(D.toRgba(ed.bits)); ctx.putImageData(img, 0, 0);
    }
    function reset() { ed.zoom = 100; ed.panX = 0; ed.panY = 0; sync(); render(); }
    file.addEventListener('change', function () {
      var f = file.files[0];
      if (!f) return;
      if (/\.bin$/i.test(f.name)) {
        f.arrayBuffer().then(function (buf) {
          var bits = D.unpack(new Uint8Array(buf)), c = h('canvas', { width: D.W, height: D.H }), cc = c.getContext('2d'), im = cc.createImageData(D.W, D.H);
          im.data.set(D.toRgba(bits, [0, 0, 0], [255, 255, 255])); cc.putImageData(im, 0, 0);
          ed.pic = c; ed.rotate = 0; ed.method = 'threshold'; method.value = 'threshold'; reset();
        }).catch(function (e) { toast(errorText(e), true); });
        return;
      }
      var url = URL.createObjectURL(f), im = new Image();
      im.onload = function () { ed.pic = im; ed.rotate = 0; reset(); URL.revokeObjectURL(url); };
      im.onerror = function () { toast(t('e.type'), true); };
      im.src = url;
    });
    var drag = null, pointers = {};
    preview.addEventListener('pointerdown', function (e) {
      pointers[e.pointerId] = { x: e.clientX, y: e.clientY }; preview.setPointerCapture(e.pointerId);
      drag = { x: e.clientX, y: e.clientY, px: ed.panX, py: ed.panY, zoom: ed.zoom, dist: pinchDistance() };
    });
    function pinchDistance() { var p = Object.keys(pointers).map(function (k) { return pointers[k]; }); return p.length === 2 ? Math.hypot(p[0].x - p[1].x, p[0].y - p[1].y) : 0; }
    preview.addEventListener('pointermove', function (e) {
      if (!drag || !pointers[e.pointerId]) return;
      pointers[e.pointerId] = { x: e.clientX, y: e.clientY };
      var scale = D.W / (preview.clientWidth || D.W), d = pinchDistance();
      if (d && drag.dist) ed.zoom = Math.max(10, Math.min(400, Math.round(drag.zoom * d / drag.dist)));
      else { ed.panX = Math.max(-250, Math.min(250, Math.round(drag.px + (e.clientX - drag.x) * scale))); ed.panY = Math.max(-180, Math.min(180, Math.round(drag.py + (e.clientY - drag.y) * scale))); }
      sync(); render();
    });
    function end(e) { delete pointers[e.pointerId]; drag = null; }
    preview.addEventListener('pointerup', end); preview.addEventListener('pointercancel', end);
    preview.addEventListener('wheel', function (e) { if (!ed.pic) return; e.preventDefault(); ed.zoom = Math.max(10, Math.min(400, ed.zoom - Math.sign(e.deltaY) * 5)); sync(); render(); }, { passive: false });
    var send = h('button', { type: 'button', text: t('ss.upload'), on: { click: function () {
      if (!ed.pic) { toast(t('ss.noImage'), true); return; }
      var target = dest.value, url = '/api/screensavers/upload' + (target === 'single' ? '?single=1' : target === 'auto' ? '' : '?slot=' + target);
      send.disabled = true;
      postFile(url, 'screensaver.bin', D.pack(ed.bits)).then(function (text) {
        toast(t('ss.sent'));
        var res = {};
        try { res = JSON.parse(text); } catch (e) { /* plain fallback */ }
        bumpVer(res.single ? 'single' : 'slot:' + res.slot);
        S.screensavers = null;
        return fetchOnce('screensavers', function () {
          return api('/api/screensavers').then(function (nextSs) { S.screensavers = nextSs; return nextSs; });
        });
      }).then(function (nextSs) {
        if (onUpdated && nextSs) onUpdated(nextSs);
      }, function (e) { toast(errorText(e), true); })
        .then(function () { send.disabled = false; });
    } } });
    render();
    return {
      updateDest: updateDest,
      el: card(t('ss.editor'), null,
        h('div', { className: 'ss-layout' },
          h('div', null, field(t('ss.source'), file), h('div', { className: 'eink-bezel' }, preview), h('div', { className: 'hint', text: t('ss.hint') }),
            h('div', { className: 'row', style: 'margin-top:8px' }, fit,
              h('button', { type: 'button', className: 'ghost small', text: t('ss.rotate'), on: { click: function () { ed.rotate = (ed.rotate + 90) % 360; render(); } } }),
              h('button', { type: 'button', className: 'ghost small', text: t('ss.reset'), on: { click: reset } }))),
          h('div', null, field(t('ss.method'), method), ctrlTh, ctrlBr, ctrlCo, invert, ctrlZoom, ctrlPanX, ctrlPanY)),
        h('div', { className: 'ss-send' }, h('div', { className: 'grow' }, field(t('ss.dest'), dest)), send))
    };
  }

  function modeCard(ss, onUpdated) {
    var mode = select([['single', t('ss.modeSingle')], ['cycle', t('ss.modeCycle')], ['shuffle', t('ss.modeShuffle')]], ss.mode);
    mode.addEventListener('change', function () {
      act(api('/api/screensavers/select', { mode: mode.value }), t('saved')).then(function (nextSs) {
        S.screensavers = nextSs;
      }, function () {});
    });
    var single = ss.single
      ? h('div', { className: 'slot', style: 'max-width:260px' }, thumbImg('/screensavers/thumb?single=1&v=' + verFor('single'), t('ss.single'), false),
          h('div', { className: 'row', style: 'margin-top:6px' }, h('a', { className: 'btn ghost small', href: '/screensavers/download?single=1', text: 'BIN' }),
            h('button', { type: 'button', className: 'danger small', text: t('delete'), on: { click: function () {
              if (!confirm(t('confirm.delete', t('ss.single')))) return;
              act(api('/api/screensavers/delete', { single: true }), t('book.deleted')).then(function (nextSs) {
                S.screensavers = nextSs; bumpVer('single'); onUpdated(nextSs);
              }, function () {});
            } } })))
      : h('p', { className: 'muted', text: t('ss.noSingle') });
    return card(t('ss.mode'), null, field(t('ss.mode'), mode), h('h3', { style: 'margin-top:12px', text: t('ss.single') }), single);
  }

  function slotsCard(ss, onUpdated) {
    return card(t('ss.slots'), h('span', { className: 'meta', text: ss.slots.filter(function (s) { return s.populated; }).length + ' / ' + ss.maxSlots }),
      h('div', { className: 'slots' }, ss.slots.map(function (s) {
        return h('div', { className: 'slot' }, h('div', { className: 'meta', text: t('ss.slot', s.slot) }),
          s.populated ? thumbImg('/screensavers/thumb?slot=' + s.slot + '&v=' + verFor('slot:' + s.slot), t('ss.slot', s.slot), true)
                      : h('div', { className: 'empty', text: t('ss.empty') }),
          s.populated ? h('div', { className: 'row', style: 'margin-top:6px' },
            h('button', { type: 'button', className: 'ghost small', text: t('ss.use'), on: { click: function () {
              act(api('/api/screensavers/select', { slot: s.slot }), t('saved')).then(function (nextSs) {
                S.screensavers = nextSs; bumpVer('single'); onUpdated(nextSs);
              }, function () {});
            } } }),
            h('a', { className: 'btn ghost small', href: '/screensavers/download?slot=' + s.slot, text: 'BIN' }),
            h('button', { type: 'button', className: 'danger small', text: '✕', title: t('delete'), on: { click: function () {
              if (!confirm(t('confirm.delete', t('ss.slot', s.slot)))) return;
              act(api('/api/screensavers/delete', { slot: s.slot }), t('book.deleted')).then(function (nextSs) {
                S.screensavers = nextSs; bumpVer('slot:' + s.slot); onUpdated(nextSs);
              }, function () {});
            } } })) : null);
      })));
  }

  // ---- Settings ------------------------------------------------------------
  var GESTURES = ['short', 'double', 'triple', 'quad', 'long', 'extraLong', 'clickHold'], TIMINGS = ['gap', 'sequence', 'long', 'veryLong', 'debounce'], MENU = [2, 5, 6, 8, 7, 9];
  var SET_CATS = ['reading', 'device', 'controls', 'wifi', 'system'], activeSetCat = 'reading';
  function settingsView(panel, gen) {
    if (S.settings) {
      renderPanelSync(panel, settingsCards(S.settings), null);
      return;
    }
    if (!panel.rendered) renderPanelSync(panel, [h('p', { className: 'muted', text: t('loading') })], null);
    fetchOnce('settings', function () {
      return api('/api/settings').then(function (s) { S.settings = s; return s; });
    }).then(function (s) {
      if (gen !== routeGen) return;
      renderPanelSync(panel, settingsCards(s), null);
    }, function (e) {
      if (gen !== routeGen) return;
      panel.el.textContent = errorText(e);
      panel.dirty = true;
    });
  }
  function saveRow(collect, onSaved) {
    var b = h('button', { type: 'button', text: t('save') });
    b.addEventListener('click', function () {
      b.disabled = true;
      act(api('/api/settings', collect()), t('saved')).then(function (s) {
        S.settings = s;
        if (S.status && s.language !== S.status.language) {
          S.status.language = s.language;
          if (!store.get('lang', null)) {
            setLang(s.language);
            translateChrome();
            markDirty();
            route();
            return;
          }
        }
        if (onSaved) onSaved(s);
        PANELS.settings.dirty = false;
      }, function () {}).then(function () { b.disabled = false; });
    });
    return h('div', { className: 'row end', style: 'margin-top:10px' }, b);
  }
  function setBlock(title) {
    return h('section', { className: 'set-section' }, h('header', null, h('h2', { text: title })), [].slice.call(arguments, 1));
  }
  function settingsCards(s) {
    var st = S.status;

    var font = select([8, 10, 12, 14].map(function (v) { return [v, t('font.' + v) + ' (' + v + ')']; }), s.fontSize);
    var gap = select([0, 1, 2, 3].map(function (v) { return [v, t('gap.' + v) + ' (' + v + ' px)']; }), s.lineGap);
    var sleepOpts = [30, 60, 120, 300, 600, 1800];
    if (sleepOpts.indexOf(s.sleepTimeout) < 0) sleepOpts.push(s.sleepTimeout);
    var sleep = select(sleepOpts.map(function (v) { return [v, v < 60 ? v + ' s' : Math.round(v / 60) + ' min']; }), s.sleepTimeout);
    var bionic = check(t('set.bionic'), s.bionic), hgap = check(t('set.hgap'), s.halfParagraphGaps), noScr = check(t('set.noScr'), s.noScreensaver), lockSleep = check(t('set.lockSleep'), s.lockOnSleep);
    var statusbar = select([0, 1, 2].map(function (v) { return [v, t('sb.' + v)]; }), s.statusbar), lockIcon = check(t('set.lockIcon'), s.lockIcon), bmToggle = check(t('set.bmToggle'), s.bookmarkToggle), darkMode = check(t('set.darkMode'), s.darkMode);
    var readingPane = [
      setBlock(t('set.reading'), h('div', { className: 'grid' }, field(t('set.font'), font), field(t('set.lineGap'), gap), field(t('set.sleep'), sleep)),
        bionic, hgap, noScr, lockSleep,
        saveRow(function () { return { fontSize: +font.value, lineGap: +gap.value, sleepTimeout: +sleep.value, bionic: bionic.input.checked, halfParagraphGaps: hgap.input.checked, noScreensaver: noScr.input.checked, lockOnSleep: lockSleep.input.checked }; })),
      setBlock(t('set.display'), field(t('set.statusbar'), statusbar), darkMode, lockIcon, bmToggle,
        saveRow(function () { return { statusbar: +statusbar.value, darkMode: darkMode.input.checked, lockIcon: lockIcon.input.checked, bookmarkToggle: bmToggle.input.checked }; }))
    ];

    var language = select(st.languages.map(function (l) { return [l.code, l.name]; }), s.language);
    var title = h('input', { type: 'text', maxLength: 31, value: s.headerTitle, placeholder: s.headerTitleDefault }), flip = check(t('set.flip'), s.flipScreen);
    var sleepIcon = check(t('set.sleepIcon'), s.sleepIcon), battery = check(t('set.battery'), s.batteryIndicators);
    var menuOpts = [[-1, t('set.hidden')]].concat(MENU.map(function (v) { return [v, t('m.' + v)]; }));
    var menu = MENU.map(function (v, i) { return select(menuOpts, s.libraryMenu[i] === undefined ? -1 : s.libraryMenu[i]); });
    var menuReset = h('button', { type: 'button', className: 'ghost small', text: t('set.menuReset'), on: { click: function () {
      act(api('/api/settings', { libraryMenuReset: true }), t('saved')).then(function (ns) {
        S.settings = ns; markDirty('settings'); route();
      }, function () {});
    } } });
    var devicePane = [
      setBlock(t('set.language'), language, saveRow(function () { return { language: language.value }; })),
      setBlock(t('set.device'), field(t('set.header'), title, t('set.headerHint', s.headerTitleDefault)), flip,
        saveRow(function () { return { headerTitle: title.value, flipScreen: flip.input.checked }; }, function (ns) { title.value = ns.headerTitle; })),
      setBlock(t('set.icons'), sleepIcon, battery, saveRow(function () { return { sleepIcon: sleepIcon.input.checked, batteryIndicators: battery.input.checked }; })),
      setBlock(t('set.menu'), h('p', { className: 'hint', text: t('set.menuHint') }),
        h('div', { className: 'grid' }, menu.map(function (m, i) { return field(t('set.slotN', i + 1), m); })),
        h('div', { className: 'row end', style: 'margin-top:10px' }, menuReset),
        saveRow(function () { return { libraryMenu: menu.map(function (m) { return +m.value; }).filter(function (v) { return v >= 0; }) }; }))
    ];

    var actions = [0, 1, 2, 3, 4, 5, 6, 7, 8].map(function (v) { return [v, t('a.' + v)]; });
    var gestures = GESTURES.map(function (g) { return select(actions, s.buttons[g]); });
    var timings = TIMINGS.map(function (k) { var v = s.timings[k]; return h('input', { type: 'number', min: v.min, max: v.max, value: v.value }); });
    var controlsPane = [
      setBlock(t('set.buttons'), h('p', { className: 'hint', text: t('set.buttonsHint') }),
        h('div', { className: 'grid' }, gestures.map(function (sel, i) { return field(t('g.' + GESTURES[i]), sel); })),
        saveRow(function () { var b = {}; GESTURES.forEach(function (g, i) { b[g] = +gestures[i].value; }); return { buttons: b }; })),
      setBlock(t('set.timings'), h('div', { className: 'grid' }, timings.map(function (input, i) {
        var v = s.timings[TIMINGS[i]];
        return field(t('t.' + TIMINGS[i]), input, t('set.default', v.default) + ' · ' + v.min + '–' + v.max);
      })), saveRow(function () { var o = {}; TIMINGS.forEach(function (k, i) { o[k] = timings[i].value === '' ? null : +timings[i].value; }); return { timings: o }; }))
    ];

    var wifiMax = s.wifiMaxNetworks || 4;
    var wifiNets = Array.isArray(s.wifiNetworks) ? s.wifiNetworks : (s.wifi && s.wifi.ssid ? [s.wifi] : []);
    var wifiListNode = wifiNets.length
      ? h('ul', { className: 'list' }, wifiNets.map(function (nw) {
          var rm = h('button', { type: 'button', className: 'danger small', text: t('delete'), on: { click: function () {
            rm.disabled = true;
            act(api('/api/settings', { wifi: { remove: nw.ssid } }), t('saved')).then(function (ns) {
              S.settings = ns; markDirty('settings'); route();
            }, function () { rm.disabled = false; });
          } } });
          return h('li', { className: 'row' },
            h('span', { className: 'grow' }, h('b', { text: nw.ssid }), ' ',
              h('span', { className: 'badge', text: t(nw.hasPassword ? 'set.wifiProtected' : 'set.wifiOpen') })),
            rm);
        }))
      : h('p', { className: 'muted', text: t('set.wifiNone') });
    var ssid = h('input', { type: 'text', maxLength: 32, value: '' }), pass = h('input', { type: 'password', maxLength: 64, placeholder: t('set.passKeep'), autocomplete: 'new-password' });
    var wifiSave = h('button', { type: 'button', text: t('save'), on: { click: function () {
      var name = ssid.value.trim();
      if (!name) { toast(t('set.wifiNeedSsid'), true); return; }
      wifiSave.disabled = true;
      act(api('/api/settings', { wifi: { add: { ssid: name, password: pass.value } } }), t('saved')).then(function (ns) {
        S.settings = ns; markDirty('settings'); route();
      }, function () {}).then(function () { wifiSave.disabled = false; });
    } } });
    var wifiPane = [
      setBlock(t('set.wifiSaved') + ' (' + wifiNets.length + ' / ' + wifiMax + ')', wifiListNode),
      setBlock(t('set.wifi'), h('div', { className: 'grid' }, field(t('set.ssid'), ssid), field(t('set.pass'), pass)),
        h('p', { className: 'hint', text: t('set.wifiHint', wifiMax) }),
        h('div', { className: 'row end', style: 'margin-top:10px' }, wifiSave))
    ];

    var net = st.network.mode === 'sta' ? t('st.sta', st.network.ssid || '') : st.network.mode === 'ap' ? t('st.ap') : t('st.off');
    var backupDate = new Date().toISOString().slice(0, 10);
    var dlBackup = h('a', { className: 'btn', href: '/api/backup', download: 'pala-one-backup-' + backupDate + '.json', text: t('backup.download') });
    var restoreInput = h('input', { type: 'file', accept: '.json,application/json', hidden: true });
    var restoreBtn = h('button', { type: 'button', className: 'ghost', text: t('backup.restore'), on: { click: function () { restoreInput.click(); } } });
    restoreInput.addEventListener('change', function () {
      var f = restoreInput.files && restoreInput.files[0];
      restoreInput.value = '';
      if (!f) return;
      var readText = typeof f.text === 'function'
        ? f.text()
        : f.arrayBuffer().then(function (buf) { return new TextDecoder().decode(buf); });
      readText.then(function (raw) {
        var parsed;
        try { parsed = JSON.parse(raw); } catch (e) { parsed = null; }
        if (!parsed || typeof parsed !== 'object' || parsed.schemaVersion !== 1) {
          toast(t('backup.badFile'), true);
          return;
        }
        var bookCount = Array.isArray(parsed.books) ? parsed.books.length : 0;
        if (!confirm(t('backup.confirm', bookCount))) return;
        restoreBtn.disabled = true;
        act(api('/api/restore', parsed)).then(function (res) {
          S.settings = null;
          invalidateLibraryData();
          return refresh().then(function () {
            if (!store.get('lang', null)) setLang(S.status.language);
            translateChrome();
            markDirty();
            toast(t('backup.restored', res.restoredBooks || 0, res.matchedBooks || 0, res.restoredBookmarks || 0));
            route();
          });
        }, function () {}).then(function () { restoreBtn.disabled = false; });
      }, function () { toast(t('backup.badFile'), true); });
    });

    var sure = check(t('set.resetConfirm'), false), wipe = h('button', { type: 'button', className: 'danger', disabled: true, text: t('set.resetGo') });
    sure.input.addEventListener('change', function () { wipe.disabled = !sure.input.checked; });
    wipe.addEventListener('click', function () {
      if (!confirm(t('set.resetText'))) return;
      act(api('/api/reset', { confirm: true }), t('set.resetDone')).catch(function () {});
    });
    var systemPane = [
      setBlock(t('set.status'), h('div', { className: 'stats' },
        [[t('firmware'), st.firmware], [t('st.build'), st.build], [t('st.network'), net + (st.network.ip ? ' · ' + st.network.ip : '')],
         [t('storage'), humanBytes(st.storage.used) + ' / ' + humanBytes(st.storage.total)], [t('books'), st.library.books + ' / ' + st.limits.books],
         [t('st.uptime'), Math.round(st.uptimeMs / 60000) + ' min'], [t('st.heap'), humanBytes(st.freeHeap)]].map(function (r) {
          return h('div', null, h('b', { text: r[1] }), h('span', { text: r[0] }));
        }))),
      setBlock(t('backup.title'), h('p', { className: 'hint', text: t('backup.desc') }), restoreInput,
        h('div', { className: 'row', style: 'margin-top:8px' }, dlBackup, restoreBtn)),
      setBlock(t('set.reset'), h('p', { text: t('set.resetText') }), sure, h('div', { className: 'row end' }, wipe))
    ];

    var map = { reading: readingPane, device: devicePane, controls: controlsPane, wifi: wifiPane, system: systemPane };
    var catBtns = {}, panes = {};
    function selectCat(cat) {
      activeSetCat = cat;
      SET_CATS.forEach(function (c) {
        catBtns[c].setAttribute('aria-pressed', String(c === cat));
        panes[c].hidden = c !== cat;
      });
    }
    SET_CATS.forEach(function (c) {
      catBtns[c] = h('button', { type: 'button', text: t('set.cat.' + c), 'aria-pressed': String(c === activeSetCat),
        on: { click: function () { selectCat(c); } } });
      panes[c] = h('div', { 'data-set-pane': c, hidden: c !== activeSetCat }, map[c]);
    });
    return [h('div', { className: 'set-split' },
      h('div', { className: 'set-cats', role: 'tablist' }, SET_CATS.map(function (c) { return catBtns[c]; })),
      h('div', { className: 'set-panes' }, SET_CATS.map(function (c) { return panes[c]; })))];
  }

  // ---- Routing -------------------------------------------------------------
  function mountPanels() {
    if (PANELS.library.el.parentNode === view) return;
    view.textContent = '';
    VIEW_NAMES.forEach(function (n) { view.appendChild(PANELS[n].el); });
  }
  function renderPanelSync(panel, nodes, key) {
    panel.el.textContent = '';
    add(panel.el, nodes);
    panel.rendered = true;
    panel.dirty = false;
    panel.key = key === undefined ? null : key;
  }
  function route() {
    mountPanels();
    var gen = ++routeGen;
    var parts = (location.hash.slice(1) || 'library').split('/'), name = PANELS[parts[0]] ? parts[0] : 'library';
    [].forEach.call(doc.querySelectorAll('#nav a'), function (a) {
      if (a.getAttribute('data-view') === name) a.setAttribute('aria-current', 'page'); else a.removeAttribute('aria-current');
    });
    VIEW_NAMES.forEach(function (n) { PANELS[n].el.hidden = n !== name; });

    var panel = PANELS[name], key = null;
    if (name === 'reader') {
      var book = null;
      if (parts[1] !== undefined && parts[1] !== '') {
        book = bookById(parts[1]);
        lastReaderPath = book ? book.path : '';
      } else if (lastReaderPath) {
        book = bookByPath(lastReaderPath);
        if (!book) lastReaderPath = '';
      }
      key = book ? book.path : '';
    }

    if (panel.rendered && !panel.dirty && panel.key === key) return;
    try {
      if (name === 'library') renderPanelSync(panel, libraryView(), null);
      else if (name === 'reader') renderPanelSync(panel, readerView(key), key);
      else if (name === 'bookmarks') bookmarksView(panel, gen);
      else if (name === 'screensavers') screensaversView(panel, gen);
      else if (name === 'settings') settingsView(panel, gen);
    } catch (e) {
      renderPanelSync(panel, [card(t('err.generic'), null, h('p', { text: errorText(e) }))], key);
      panel.dirty = true;
    }
  }

  [].forEach.call(doc.querySelectorAll('[data-lang]'), function (b) {
    b.addEventListener('click', function () { setLang(b.getAttribute('data-lang')); store.set('lang', lang); translateChrome(); markDirty(); route(); });
  });
  var themeBtn = doc.getElementById('themeBtn');
  if (themeBtn) {
    themeBtn.addEventListener('click', function () {
      var next = currentTheme() === 'dark' ? 'light' : 'dark';
      store.set('theme', next);
      applyTheme(next);
    });
  }
  applyTheme(store.get('theme', null));
  G.addEventListener('hashchange', route);
  refresh().then(function () {
    setLang(store.get('lang', null) || S.status.language);
    translateChrome();
    doc.getElementById('foot').textContent = 'Pala One ' + S.status.firmware;
    route();
  }, function (e) {
    view.textContent = '';
    add(view, card(t('err.generic'), null, h('p', { text: errorText(e) })));
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
