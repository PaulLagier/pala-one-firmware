// Pala One single-page app. No build step: plain ES5-style script over the
// JSON API in src/web/api.cpp. The pure helpers at the top are exported as
// Pala.app so host tests can run them without a DOM.
(function (G) {
  'use strict';
  var P = G.Pala || (G.Pala = {});

  var DICT = {
    en: {
      'nav.library': 'Library', 'nav.reader': 'Read', 'nav.bookmarks': 'Bookmarks', 'nav.screensavers': 'Screensavers', 'nav.settings': 'Settings',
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
      'book.open': 'Open', 'book.noneHere': 'No books here.', 'folder.rename': 'Rename folder', 'folder.delete': 'Delete folder', 'folder.renamed': 'Folder renamed', 'folder.newName': 'New name',
      'add.packed': 'Packed', 'add.plain': 'Uncompressed', 'add.mdShort': 'Markdown', 'add.txtShort': 'Plain text', 'ss.chooseImage': 'Choose image…', 'ss.drop': 'Drop an image here or click to choose', 'ss.noFile': 'No image chosen',
      'ss.tone': 'Tone', 'ss.position': 'Position',
      'book.title': 'Title', 'book.rename': 'Rename', 'book.renamed': 'Renamed', 'book.titleHint': 'Renames the file. Progress and bookmarks stay.',
      'read.choose': 'Choose a book', 'read.loaded': '%1 loaded', 'read.find': 'Find in book', 'read.go': 'Find', 'read.hits': '%1 matches', 'read.more': 'first %1 shown',
      'read.none': 'No matches', 'read.jump': 'Open the device here', 'read.jumped': 'Saved. The device continues here.', 'read.page': 'Go to page', 'read.pageSet': 'The device will open at page %1',
      'read.current': 'Current page on device: %1',
      'read.deviceAt': 'Device is at %1', 'read.prev': 'Previous match', 'read.next': 'Next match', 'read.count': '%1 / %2', 'read.chapters': 'Jump to chapter…', 'read.bookmarks': 'Bookmarks', 'read.progress': 'Position in book',
      'read.toDevice': 'Show device position', 'read.here': 'Continue on device from here', 'read.pinHint': 'Click anywhere in the text to choose where the device continues.',
      'read.download': 'Download text', 'read.pick': 'Pick a book to read, search and jump around in it.', 'read.loading': 'Loading the book…',
      'bm.none': 'No bookmarks yet. Set them on the device while reading.', 'bm.export': 'Export all', 'bm.open': 'Read from here', 'bm.page': 'Page %1',
      'ss.editor': 'Make a screensaver', 'ss.source': 'Image or .bin', 'ss.fit': 'Fit', 'ss.fill': 'Fill', 'ss.rotate': 'Rotate', 'ss.reset': 'Reset', 'ss.zoom': 'Zoom',
      'ss.panX': 'Move ←→', 'ss.panY': 'Move ↑↓', 'ss.brightness': 'Brightness', 'ss.contrast': 'Contrast', 'ss.threshold': 'Threshold', 'ss.method': 'Dithering',
      'ss.floyd': 'Floyd–Steinberg', 'ss.thresholdOnly': 'Threshold only', 'ss.invert': 'Invert',
      'ss.diffusion': 'Error diffusion', 'ss.pattern': 'Pattern', 'ss.none': 'None', 'ss.atkinson': 'Atkinson (crisp, high contrast)',
      'ss.jarvis': 'Jarvis–Judice–Ninke (smooth)', 'ss.stucki': 'Stucki (sharp)', 'ss.burkes': 'Burkes', 'ss.sierra': 'Sierra', 'ss.sierraLite': 'Sierra Lite',
      'ss.bayer': 'Bayer %1 (ordered)', 'ss.halftone': 'Halftone dots', 'ss.serpentine': 'Serpentine scan (fewer streaks)', 'ss.dest': 'Save to', 'ss.auto': 'Next free slot', 'ss.single': 'Single image',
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
      'nav.library': 'Bibliothek', 'nav.reader': 'Lesen', 'nav.bookmarks': 'Lesezeichen', 'nav.screensavers': 'Bildschirmschoner', 'nav.settings': 'Einstellungen',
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
      'book.open': 'Öffnen', 'book.noneHere': 'Hier sind keine Bücher.', 'folder.rename': 'Ordner umbenennen', 'folder.delete': 'Ordner löschen', 'folder.renamed': 'Ordner umbenannt', 'folder.newName': 'Neuer Name',
      'add.packed': 'Gepackt', 'add.plain': 'Unkomprimiert', 'add.mdShort': 'Markdown', 'add.txtShort': 'Reiner Text', 'ss.chooseImage': 'Bild wählen…', 'ss.drop': 'Bild hier ablegen oder klicken zum Auswählen', 'ss.noFile': 'Kein Bild gewählt',
      'ss.tone': 'Tonwerte', 'ss.position': 'Position',
      'book.title': 'Titel', 'book.rename': 'Umbenennen', 'book.renamed': 'Umbenannt', 'book.titleHint': 'Benennt die Datei um. Fortschritt und Lesezeichen bleiben.',
      'read.choose': 'Buch wählen', 'read.loaded': '%1 geladen', 'read.find': 'Im Buch suchen', 'read.go': 'Suchen', 'read.hits': '%1 Treffer', 'read.more': 'die ersten %1 angezeigt',
      'read.none': 'Keine Treffer', 'read.jump': 'Gerät hier öffnen', 'read.jumped': 'Gespeichert. Das Gerät liest hier weiter.', 'read.page': 'Zu Seite', 'read.pageSet': 'Das Gerät öffnet auf Seite %1',
      'read.current': 'Aktuelle Seite auf dem Gerät: %1',
      'read.deviceAt': 'Gerät ist bei %1', 'read.prev': 'Vorheriger Treffer', 'read.next': 'Nächster Treffer', 'read.count': '%1 / %2', 'read.chapters': 'Zu Kapitel springen…', 'read.bookmarks': 'Lesezeichen', 'read.progress': 'Position im Buch',
      'read.toDevice': 'Geräteposition zeigen', 'read.here': 'Auf dem Gerät hier weiterlesen', 'read.pinHint': 'Irgendwo in den Text klicken, um festzulegen, wo das Gerät weitermacht.',
      'read.download': 'Text herunterladen', 'read.pick': 'Buch wählen, um darin zu lesen, zu suchen und zu springen.', 'read.loading': 'Buch wird geladen…',
      'bm.none': 'Noch keine Lesezeichen. Sie werden beim Lesen auf dem Gerät gesetzt.', 'bm.export': 'Alle exportieren', 'bm.open': 'Hier lesen', 'bm.page': 'Seite %1',
      'ss.editor': 'Bildschirmschoner erstellen', 'ss.source': 'Bild oder .bin', 'ss.fit': 'Einpassen', 'ss.fill': 'Füllen', 'ss.rotate': 'Drehen', 'ss.reset': 'Zurücksetzen', 'ss.zoom': 'Zoom',
      'ss.panX': 'Verschieben ←→', 'ss.panY': 'Verschieben ↑↓', 'ss.brightness': 'Helligkeit', 'ss.contrast': 'Kontrast', 'ss.threshold': 'Schwelle', 'ss.method': 'Rasterung',
      'ss.floyd': 'Floyd–Steinberg', 'ss.thresholdOnly': 'Nur Schwelle', 'ss.invert': 'Invertieren',
      'ss.diffusion': 'Fehlerdiffusion', 'ss.pattern': 'Muster', 'ss.none': 'Keine', 'ss.atkinson': 'Atkinson (klar, kontrastreich)',
      'ss.jarvis': 'Jarvis–Judice–Ninke (weich)', 'ss.stucki': 'Stucki (scharf)', 'ss.burkes': 'Burkes', 'ss.sierra': 'Sierra', 'ss.sierraLite': 'Sierra Lite',
      'ss.bayer': 'Bayer %1 (geordnet)', 'ss.halftone': 'Halbton-Punkte', 'ss.serpentine': 'Schlangenlinien-Abtastung (weniger Streifen)', 'ss.dest': 'Speichern in', 'ss.auto': 'Nächster freier Platz', 'ss.single': 'Einzelbild',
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

  // Typical bytes per device page, from (offset, page) pairs such as saved
  // progress and bookmarks; the median ignores pairs from an older layout.
  function pageBytes(pairs) {
    var est = pairs.filter(function (p) { return p && p.page > 1 && p.offset > 0 && p.offset < 4294967295; })
      .map(function (p) { return p.offset / (p.page - 1); }).sort(function (a, b) { return a - b; });
    return est.length ? est[est.length >> 1] : 1200;
  }
  // Text ranges for bookmarks. The device only stores where a page starts, so
  // each range spans one typical page, ends at a word boundary and never runs
  // into the next bookmark.
  function bookmarkRanges(bytes, raw, marks, perPage) {
    var sorted = marks.filter(function (m) { return m.offset >= 0 && m.offset < bytes.length; })
      .slice().sort(function (a, b) { return a.offset - b.offset; });
    var dec = new TextDecoder(), at = 0, chars = 0, out = [];
    sorted.forEach(function (m) {
      chars += dec.decode(bytes.subarray(at, m.offset), { stream: true }).length;
      at = m.offset;
      if (out.length && out[out.length - 1].start === chars) return;
      out.push({ start: chars, page: m.page, offset: m.offset, label: m.label || '' });
    });
    var len = Math.max(200, Math.round(perPage * raw.length / Math.max(1, bytes.length)));
    out.forEach(function (r, i) {
      var limit = i + 1 < out.length ? out[i + 1].start : raw.length, end = Math.min(r.start + len, limit);
      while (end < limit && end - r.start < len + 40 && /\S/.test(raw[end])) end++;
      r.end = end;
    });
    return out;
  }

  function stemOf(name) { return String(name).replace(/^.*[\\/]/, '').replace(/(\.md)?\.pbt$|\.(txt|text|md|markdown|epub)$/i, ''); }
  function bookTitle(path) { return stemOf(path).replace(/_/g, ' '); }
  function bookExt(name) { var m = /(\.md\.pbt|\.pbt|\.md|\.txt)$/i.exec(name); return m ? m[1] : ''; }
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

  P.app = { DICT: DICT, packStored: packStored, packQueue: packQueue, t: t, setLang: setLang, humanBytes: humanBytes, bookFormat: bookFormat, fold: fold, findAll: findAll, utf8Offset: utf8Offset, prepareUpload: prepareUpload, kindOf: kindOf, stemOf: stemOf, bookTitle: bookTitle, textChunks: textChunks, chapterList: chapterList, pageBytes: pageBytes, bookmarkRanges: bookmarkRanges };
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
    doc.getElementById('sub').textContent = t('firmware') + ' ' + S.status.firmware;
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
  var queue = [], activeFolder = '*', showUploadOpts = false, folderForm = null;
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
      optsBadge.textContent = t(pack.input.checked ? 'add.packed' : 'add.plain') + ' · ' + t(epubSel.value === 'txt' ? 'add.txtShort' : 'add.mdShort');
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
      var focused = queue.filter(function (j) { return j._elName && j._elName === doc.activeElement; })[0];
      var caret = focused ? focused._elName.selectionStart : 0;
      list.textContent = '';
      queue.forEach(function (job) { list.appendChild(jobRow(job, draw)); });
      if (focused && focused._elName) { focused._elName.focus(); focused._elName.setSelectionRange(caret, caret); }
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
          checkTaken(job);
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

  function checkTaken(job) {
    var name = job.info.name;
    job.taken = S.library.books.some(function (b) { return b.path === '/books/' + name; }) ||
      queue.some(function (j) { return j !== job && j.info && j.info.name === name && j.state !== 'error'; });
    job.state = job.taken ? 'error' : 'ready';
    job.error = job.taken ? t('q.exists') : null;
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
    var editable = info && (job.state === 'ready' || job.taken);
    var nameEl = h('b', { text: info ? bookTitle(info.name) : job.file.name });
    job._elName = null;
    if (editable) {
      var ext = bookExt(info.name);
      nameEl = h('input', { type: 'text', className: 'title-input', value: bookTitle(info.name), 'aria-label': t('book.title'),
        on: { change: function (e) {
          info.name = P.pbt.fileName(e.target.value, ext, S.status.limits.uploadName);
          checkTaken(job);
          redraw();
        } } });
      job._elName = nameEl;
    }
    return h('li', null, h('div', { className: 'row' },
      h('div', { className: 'grow' }, nameEl, ' ',
        info ? h('span', { className: 'badge' + (info.packed ? ' solid' : ''), text: bookFormat(info.name) }) : null,
        h('div', { className: 'meta', text: meta.join(' · ') }), state,
        barFill ? h('div', { className: 'bar' }, barFill) : null),
      toggle, remove), peek);
  }

  function foldersBar() {
    var folders = S.library.folders;
    var bar = h('div', { className: 'folder-bar' });
    var current = folders.filter(function (f) { return f.path === activeFolder; })[0] || null;
    if (!current && folderForm === 'rename') folderForm = null;
    function reload() {
      invalidateLibraryData();
      return refresh().then(syncLibraryCards, syncLibraryCards);
    }
    function chip(label, value) {
      return h('button', { type: 'button', className: 'chip', 'aria-pressed': String(activeFolder === value), text: label,
        on: { click: function () { activeFolder = value; folderForm = null; renderFolderAndBooks(); } } });
    }
    var chips = h('div', { className: 'chips' }, chip(t('folder.all'), '*'));
    if (folders.length) {
      chips.appendChild(chip(t('folder.root'), ''));
      folders.forEach(function (f) { chips.appendChild(chip(f.name, f.path)); });
    }
    bar.appendChild(chips);

    var acts = h('div', { className: 'folder-acts' });
    function toggle(mode) { folderForm = folderForm === mode ? null : mode; renderFolderAndBooks(); }
    if (current) {
      acts.appendChild(h('button', { type: 'button', className: 'ghost small', text: t('folder.rename'), 'aria-expanded': String(folderForm === 'rename'),
        on: { click: function () { toggle('rename'); } } }));
      acts.appendChild(h('button', { type: 'button', className: 'danger small', text: t('folder.delete'), on: { click: function () {
        if (!confirm(t('confirm.delete', current.name))) return;
        act(api('/api/folders/delete', { folder: current.path }), t('book.deleted')).then(function () {
          activeFolder = '*';
          return reload();
        }, function () {});
      } } }));
    }
    acts.appendChild(h('button', { type: 'button', className: 'ghost small', text: '+ ' + t('folder.new'), 'aria-expanded': String(folderForm === 'new'),
      on: { click: function () { toggle('new'); } } }));
    bar.appendChild(acts);

    if (!folderForm) return h('div', null, bar);
    var renaming = folderForm === 'rename';
    var name = h('input', { type: 'text', maxLength: S.status.limits.folderPath, value: renaming ? current.path : '',
      placeholder: renaming ? t('folder.newName') : t('folder.new'), 'aria-label': renaming ? t('folder.newName') : t('folder.new') });
    function submit() {
      var v = name.value.trim();
      if (!v || (renaming && v === current.path)) return;
      var req = renaming ? api('/api/folders/rename', { folder: current.path, to: v }) : api('/api/folders', { folder: v });
      act(req, renaming ? t('folder.renamed') : t('saved')).then(function (r) {
        if (renaming && r && r.path) activeFolder = r.path;
        folderForm = null;
        return reload();
      }, function () {});
    }
    name.addEventListener('keydown', function (e) { if (e.key === 'Enter') submit(); });
    var form = h('div', { className: 'folder-form' }, name,
      h('button', { type: 'button', text: renaming ? t('book.rename') : t('folder.create'), on: { click: submit } }),
      h('button', { type: 'button', className: 'ghost', text: t('cancel'), on: { click: function () { folderForm = null; renderFolderAndBooks(); } } }),
      h('span', { className: 'hint', text: t('folder.hint') }));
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
        list.appendChild(h('li', { className: 'books-empty' }, h('p', { className: 'muted', text: t(books.length ? 'book.noneHere' : 'book.none') })));
        return;
      }
      matched.forEach(function (b) { list.appendChild(bookRow(b, list)); });
    }
    filter.addEventListener('input', draw);
    draw();
    var todo = canConvert() ? packQueue(books) : [], status = h('div', { className: 'hint' });
    var packAll = todo.length ? h('button', { type: 'button', className: 'ghost small', title: t('book.packHint'), text: t('book.packAll', todo.length), on: { click: function () {
      packAll.disabled = true;
      packNote.hidden = false;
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
      h('span', { text: t('book.col.book') }), h('span', { className: 'col-folder', text: t('book.col.folder') }), h('span', { text: t('book.col.format') }),
      h('span', { text: t('book.col.size') }), h('span', { text: t('book.col.page') }), h('span')) : null;
    var toolbar = h('div', { className: 'books-toolbar' },
      h('div', { className: 'row' }, h('h2', { text: t('books') }), countBadge, packAll),
      books.length > 6 ? h('div', { className: 'search-wrap' }, filter) : null);
    var packNote = packAll ? h('div', { className: 'pack-note', hidden: true }, status) : null;
    var showFolders = S.library.folders.length > 0 && activeFolder === '*';
    return h('section', { className: 'box books-box' + (showFolders ? '' : ' no-folder') }, toolbar, packNote, head, list);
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
    var title = bookTitle(b.path);
    var titleInput = h('input', { type: 'text', value: title, 'aria-label': t('book.title') });
    function rename() {
      var next = titleInput.value.trim();
      if (!next || next === title) return;
      run('/api/books/rename', { path: b.path, title: next }, t('book.renamed'), true);
    }
    titleInput.addEventListener('keydown', function (e) { if (e.key === 'Enter') rename(); });
    var more = h('details', { className: 'ek-more' },
      h('summary', { text: t('book.more'), 'aria-label': t('book.more') }),
      h('div', { className: 'more-menu' },
        h('div', null, h('label', { text: t('book.title') }),
          h('div', { className: 'input-row' }, titleInput, h('button', { type: 'button', className: 'ghost', text: t('book.rename'), on: { click: rename } })),
          h('div', { className: 'hint', text: t('book.titleHint') })),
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
      h('div', { className: 'book-title' }, h('b', { text: title }), h('span', { className: badgeCls + ' book-fmt-mobile', text: format }),
        h('div', { className: 'book-sub-mobile', text: (b.folder || t('folder.root')) + ' · ' + humanBytes(b.size) + ' · ' + t('book.page', b.page) })),
      h('span', { className: 'book-cell col-folder', text: b.folder || t('folder.root') }),
      h('span', { className: 'book-cell' }, h('span', { className: badgeCls, text: format })),
      h('span', { className: 'book-cell', text: humanBytes(b.size) }),
      h('span', { className: 'book-cell', text: 'p.' + b.page }),
      h('div', { className: 'book-acts' },
        h('a', { className: 'btn small', href: '#reader/' + b.id, text: t('book.open') }),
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

  // Splits text into chunks that end at a line break, so a long book becomes a
  // few hundred elements instead of one giant text node.
  function textChunks(raw, size) {
    var starts = [0];
    for (var at = size; at < raw.length; at += size) {
      var nl = raw.indexOf('\n', at);
      if (nl < 0) break;
      at = nl + 1;
      starts.push(at);
    }
    return starts;
  }
  // Markdown headings (also common in converted .txt books) and lines that
  // start with a chapter word.
  function chapterList(raw) {
    var re = /^(?:#{1,3}[ \t]+(.+)|[ \t]*((?:chapter|kapitel|book|buch|part|teil|prologue|prolog|epilogue|epilog)\b[^\n]{0,60}))$/gim;
    var out = [], m;
    while ((m = re.exec(raw)) && out.length < 500) out.push({ start: m.index, title: (m[1] || m[2]).replace(/[*_]/g, '').trim() });
    return out;
  }

  // The device appends " - p. N" to bookmark labels; the page is shown separately here.
  function bookmarkSnippet(label) { return label.replace(/\s+-\s+p\.\s*\d+$/, ''); }
  function loadBookmarks() {
    if (S.bookmarks) return Promise.resolve(S.bookmarks);
    return fetchOnce('bookmarks', function () {
      return api('/api/bookmarks').then(function (data) { S.bookmarks = data; return data; });
    });
  }
  function bookmarksOf(path) {
    return loadBookmarks().then(function (data) {
      var entry = data.books.filter(function (b) { return b.path === path; })[0];
      return entry ? entry.bookmarks : [];
    }, function () { return []; });
  }

  function readerView(bookPathKey, focus) {
    var books = S.library.books, book = bookPathKey ? bookByPath(bookPathKey) : null;
    var pick = select([['', t('read.choose')]].concat(books.map(function (b) { return [b.id, bookTitle(b.path)]; })), book ? book.id : '');
    pick.addEventListener('change', function () {
      var chosen = pick.value === '' ? null : bookById(pick.value);
      lastReaderPath = chosen ? chosen.path : '';
      location.hash = pick.value === '' ? 'reader' : 'reader/' + pick.value;
    });
    if (!book) {
      return [card(t('nav.reader'), null, h('p', { className: 'muted', text: t('read.pick') }),
        h('ul', { className: 'pick-list' }, books.map(function (b) {
          return h('li', null, h('a', { href: '#reader/' + b.id }, h('b', { text: bookTitle(b.path) }),
            h('span', { className: 'meta', text: (b.folder ? b.folder + ' · ' : '') + t('book.page', b.page) })));
        })))];
    }

    var md = /^md/.test(bookFormat(book.path));
    var status = h('p', { className: 'meta', text: t('read.loading') });
    var query = h('input', { type: 'search', placeholder: t('read.find'), 'aria-label': t('read.find') });
    var counter = h('span', { className: 'meta counter' });
    var prev = h('button', { type: 'button', className: 'ghost small', text: '‹', title: t('read.prev'), 'aria-label': t('read.prev'), disabled: true });
    var next = h('button', { type: 'button', className: 'ghost small', text: '›', title: t('read.next'), 'aria-label': t('read.next'), disabled: true });
    var chapters = h('select', { hidden: true, 'aria-label': t('read.chapters') });
    var bmPick = h('select', { hidden: true, 'aria-label': t('read.bookmarks') });
    var progress = h('input', { type: 'range', min: 0, max: 1000, value: 0, 'aria-label': t('read.progress') });
    var pct = h('span', { className: 'meta pct', text: '0%' });
    var pane = h('div', { className: 'book-text' + (md ? ' md' : ''), tabindex: '0' });
    var pinText = h('span', { className: 'meta pin-text', text: t('read.pinHint') });
    var here = h('button', { type: 'button', className: 'small', text: t('read.here'), disabled: true });
    var toDevice = h('button', { type: 'button', className: 'ghost small', text: t('read.toDevice'), hidden: true });
    var currentMeta = h('span', { className: 'meta', text: t('read.current', book.page) });
    var page = h('input', { type: 'number', min: 1, value: book.page, 'aria-label': t('read.page') });
    var download = h('button', { type: 'button', className: 'ghost small', text: t('read.download'), disabled: true });

    var text = null, starts = [], chunkEls = [], found = [], current = -1, pin = -1, marks = [], bms = [];
    function chunkIndex(pos) {
      var lo = 0, hi = starts.length - 1;
      while (lo < hi) { var mid = (lo + hi + 1) >> 1; if (starts[mid] <= pos) lo = mid; else hi = mid - 1; }
      return lo;
    }
    function hitsIn(i) {
      var a = starts[i], z = i + 1 < starts.length ? starts[i + 1] : text.raw.length, out = [];
      // Hits are sorted; binary search for the first that ends after `a`.
      var lo = 0, hi = found.length;
      while (lo < hi) { var mid = (lo + hi) >> 1; if (found[mid].end <= a) lo = mid + 1; else hi = mid; }
      for (var k = lo; k < found.length && found[k].start < z; k++) out.push(k);
      return out;
    }
    function bmAt(pos) {
      for (var b = 0; b < bms.length; b++) if (bms[b].start <= pos && pos < bms[b].end) return bms[b];
      return null;
    }
    // Cuts the chunk wherever a match, bookmark or the pin starts or ends, so
    // each piece has one look.
    function renderChunk(i) {
      var raw = text.raw, a = starts[i], z = i + 1 < starts.length ? starts[i + 1] : raw.length;
      var el = chunkEls[i], list = hitsIn(i), cuts = [a, z];
      function cut(p) { if (p > a && p < z) cuts.push(p); }
      list.forEach(function (k) { cut(found[k].start); cut(found[k].end); });
      bms.forEach(function (b) { cut(b.start); cut(b.end); });
      cut(pin);
      cuts.sort(function (x, y) { return x - y; });
      el.textContent = '';
      var hi = 0, box = null, boxBm = null;
      for (var c = 0; c + 1 < cuts.length; c++) {
        var p = cuts[c], q = cuts[c + 1];
        if (q === p) continue;
        var bm = bmAt(p);
        if (bm !== boxBm) {
          boxBm = bm;
          box = bm ? el.appendChild(h('span', { className: 'bm', title: t('bm.page', bm.page) })) : null;
          if (bm && bm.start === p) box.appendChild(h('span', { className: 'bm-flag', 'aria-hidden': 'true' }));
        }
        var parent = box || el;
        if (p === pin) parent.appendChild(h('span', { className: 'pin', 'aria-hidden': 'true' }));
        while (hi < list.length && found[list[hi]].end <= p) hi++;
        var k = hi < list.length && found[list[hi]].start <= p ? list[hi] : -1;
        if (k < 0) { parent.appendChild(doc.createTextNode(raw.slice(p, q))); continue; }
        var m = h('mark', { text: raw.slice(p, q), className: k === current ? 'current' : '' });
        if (p === found[k].start) marks[k] = m;
        parent.appendChild(m);
      }
    }
    function renderAll() { marks = []; for (var i = 0; i < starts.length; i++) renderChunk(i); }
    function scrollToEl(el) {
      if (!el || typeof el.offsetTop !== 'number' || typeof pane.scrollTop !== 'number') return;
      pane.scrollTop = Math.max(0, el.offsetTop - pane.clientHeight / 3);
    }
    function setPin(pos, scroll) {
      var old = pin;
      pin = pos;
      if (old >= 0) renderChunk(chunkIndex(old));
      var ci = chunkIndex(pos);
      renderChunk(ci);
      var snippet = text.raw.slice(pos, pos + 60).replace(/\s+/g, ' ').trim();
      pinText.textContent = '“' + snippet + (snippet.length >= 50 ? '…' : '') + '”';
      here.disabled = false;
      if (scroll) {
        var p = chunkEls[ci].getElementsByClassName ? chunkEls[ci].getElementsByClassName('pin')[0] : null;
        scrollToEl(p);
      }
    }
    function showHit(k) {
      if (!found.length) return;
      k = (k + found.length) % found.length;
      if (marks[current]) marks[current].className = '';
      current = k;
      counter.textContent = t('read.count', k + 1, found.length);
      setPin(found[k].start, false);
      if (marks[k]) { marks[k].className = 'current'; scrollToEl(marks[k]); }
    }
    var searchTimer = null, lastQuery = '';
    function search() {
      if (!text || query.value === lastQuery) return;
      lastQuery = query.value;
      var r = findAll(text.raw, query.value, text.folded, 5000);
      text.folded = r.cache; found = r.hits; current = -1;
      renderAll();
      prev.disabled = next.disabled = !found.length;
      if (r.empty) { counter.textContent = ''; return; }
      if (!r.total) { counter.textContent = t('read.none'); return; }
      counter.textContent = t('read.count', 0, r.total) + (r.total > found.length ? ' · ' + t('read.more', found.length) : '');
      var after = pin < 0 ? 0 : pin, first = 0;
      while (first < found.length && found[first].start < after) first++;
      showHit(first < found.length ? first : 0);
    }
    query.addEventListener('input', function () { clearTimeout(searchTimer); searchTimer = setTimeout(search, 250); });
    query.addEventListener('keydown', function (e) {
      if (e.key !== 'Enter') return;
      e.preventDefault();
      if (query.value !== lastQuery) { clearTimeout(searchTimer); search(); }
      else showHit(current + (e.shiftKey ? -1 : 1));
    });
    prev.addEventListener('click', function () { showHit(current - 1); });
    next.addEventListener('click', function () { showHit(current + 1); });
    bmPick.addEventListener('change', function () {
      if (bmPick.value === '') return;
      setPin(+bmPick.value, true);
      bmPick.value = '';
    });
    chapters.addEventListener('change', function () {
      if (chapters.value === '') return;
      setPin(+chapters.value, true);
      chapters.value = '';
    });
    progress.addEventListener('input', function () {
      pane.scrollTop = (pane.scrollHeight - pane.clientHeight) * progress.value / 1000;
    });
    pane.addEventListener('scroll', function () {
      var span = pane.scrollHeight - pane.clientHeight, f = span > 0 ? pane.scrollTop / span : 0;
      progress.value = Math.round(f * 1000);
      pct.textContent = Math.round(f * 100) + '%';
    });
    function indexAt(node, offset) {
      if (!node || node.nodeType !== 3) return -1;
      var chunk = node.parentNode;
      while (chunk && chunk !== pane && !(chunk.hasAttribute && chunk.hasAttribute('data-chunk'))) chunk = chunk.parentNode;
      if (!chunk || chunk === pane) return -1;
      var pos = starts[+chunk.getAttribute('data-chunk')], walker = doc.createTreeWalker(chunk, 4), n;
      while ((n = walker.nextNode())) { if (n === node) return pos + offset; pos += n.nodeValue.length; }
      return -1;
    }
    pane.addEventListener('click', function (e) {
      if (!text) return;
      var sel = G.getSelection && G.getSelection(), node = null, offset = 0;
      if (sel && sel.rangeCount && !sel.isCollapsed) { var r = sel.getRangeAt(0); node = r.startContainer; offset = r.startOffset; }
      else if (doc.caretPositionFromPoint) { var cp = doc.caretPositionFromPoint(e.clientX, e.clientY); if (cp) { node = cp.offsetNode; offset = cp.offset; } }
      else if (doc.caretRangeFromPoint) { var cr = doc.caretRangeFromPoint(e.clientX, e.clientY); if (cr) { node = cr.startContainer; offset = cr.startOffset; } }
      var pos = indexAt(node, offset);
      if (pos < 0) return;
      for (var back = 0; back < 40 && pos > 0 && /\S/.test(text.raw[pos - 1]); back++) pos--;
      setPin(pos, false);
    });
    function deviceIndex() {
      if (!text || book.offset == null || book.offset >= 4294967295 || book.offset > text.bytes.length) return -1;
      return new TextDecoder().decode(text.bytes.subarray(0, book.offset)).length;
    }
    function showDevice() {
      var i = deviceIndex();
      currentMeta.textContent = i >= 0 ? t('read.deviceAt', Math.round(i * 100 / Math.max(1, text.raw.length)) + '%') : t('read.current', book.page);
      toDevice.hidden = i < 0;
      return i;
    }
    toDevice.addEventListener('click', function () { var i = deviceIndex(); if (i >= 0) setPin(i, true); });
    here.addEventListener('click', function () {
      if (pin < 0) return;
      var offset = utf8Offset(text.raw, pin);
      act(api('/api/books/jump', { path: book.path, offset: offset }), t('read.jumped')).then(function () {
        book.offset = offset;
        showDevice();
        markDirty('library');
      }, function () {});
    });
    var goPage = h('button', { type: 'button', className: 'ghost small', text: t('read.page'), on: { click: function () {
      var n = parseInt(page.value, 10);
      if (n > 0) act(api('/api/books/jump', { path: book.path, page: n }), t('read.pageSet', n)).then(function () {
        book.page = n;
        book.offset = null;
        showDevice();
        markDirty('library');
        // The device resolves the page to a byte offset; fetch it to place the marker.
        return api('/api/library').then(function (lib) {
          var fresh = lib.books.filter(function (b) { return b.path === book.path; })[0];
          if (fresh) { book.offset = fresh.offset; if (text) showDevice(); }
        });
      }).catch(function () {});
    } } });
    download.addEventListener('click', function () {
      if (!text) return;
      var url = URL.createObjectURL(new Blob([text.bytes], { type: md ? 'text/markdown' : 'text/plain' }));
      var a = h('a', { href: url, download: bookTitle(book.path) + (md ? '.md' : '.txt') });
      doc.body.appendChild(a); a.click(); a.remove();
      setTimeout(function () { URL.revokeObjectURL(url); }, 1000);
    });

    function showBookmarks(list) {
      bms = bookmarkRanges(text.bytes, text.raw, list, pageBytes(list.concat([book])));
      if (!bms.length) return;
      add(bmPick, [h('option', { value: '', text: t('read.bookmarks') + ' (' + bms.length + ')' })].concat(bms.map(function (b) {
        return h('option', { value: String(b.start), text: t('bm.page', b.page) + (b.label ? ' · ' + bookmarkSnippet(b.label).slice(0, 50) : '') });
      })));
      bmPick.value = '';
      bmPick.hidden = false;
    }
    Promise.all([loadText(book), bookmarksOf(book.path)]).then(function (r) {
      var c = r[0];
      text = c;
      status.textContent = t('read.loaded', humanBytes(c.bytes.length));
      starts = textChunks(c.raw, 4000);
      chunkEls = starts.map(function (_, i) { return h('div', { className: 'chunk', 'data-chunk': String(i) }); });
      add(pane, chunkEls);
      showBookmarks(r[1]);
      renderAll();
      download.disabled = false;
      var ch = chapterList(c.raw);
      if (ch.length > 1) {
        add(chapters, [h('option', { value: '', text: t('read.chapters') })].concat(ch.map(function (x) {
          return h('option', { value: String(x.start), text: x.title.slice(0, 70) });
        })));
        chapters.value = '';
        chapters.hidden = false;
      }
      var dev = showDevice(), target = focus == null ? null : bms.filter(function (b) { return b.offset === focus; })[0];
      if (target) setPin(target.start, true);
      else if (dev >= 0) setPin(dev, true);
    }, function (e) { status.textContent = errorText(e); });
    // A bookmark link opens the reader once; drop the offset so a later visit
    // keeps the reader as it was and the same link can be followed again.
    if (focus != null && G.history && G.history.replaceState) G.history.replaceState(null, '', '#reader/' + book.id);

    var head = h('div', { className: 'reader-head' },
      h('div', { className: 'reader-title' }, pick, h('span', { className: 'badge', text: bookFormat(book.path) }), status),
      download);
    var tools = h('div', { className: 'reader-tools' },
      h('div', { className: 'reader-find' }, query, prev, next, counter),
      h('div', { className: 'reader-jump' }, chapters, bmPick, h('div', { className: 'reader-progress' }, progress, pct)));
    var foot = h('div', { className: 'reader-foot' },
      h('div', { className: 'reader-pin' }, pinText, h('div', { className: 'row' }, here, toDevice)),
      h('div', { className: 'row' }, currentMeta, page, goPage));
    return [h('section', { className: 'box reader-box' }, head, tools, pane, foot)];
  }

  // ---- Bookmarks -----------------------------------------------------------
  function renderBookmarks(target, data) {
    target.textContent = '';
    if (!data.books.length) { target.appendChild(card(t('nav.bookmarks'), null, h('p', { className: 'muted', text: t('bm.none') }))); return; }
    data.books.forEach(function (book) {
      var item = bookByPath(book.path) || book;
      target.appendChild(card(book.name, h('a', { className: 'btn ghost small', href: '/exportbm?book=' + book.id, text: t('bm.export') }),
        h('ul', { className: 'list' }, book.bookmarks.map(function (m) {
          return h('li', null, h('div', { className: 'row' },
            h('div', { className: 'grow' }, h('span', { className: 'badge', text: t('bm.page', m.page) }), ' ', bookmarkSnippet(m.label || '')),
            h('a', { className: 'btn ghost small', href: '#reader/' + item.id + '/' + m.offset, text: t('bm.open') }),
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
                markDirty('bookmarks', 'reader');
                route();
              }, function () {});
            } } })));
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
    loadBookmarks().then(function (data) {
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
  var D = P.dither, ed = { pic: null, rotate: 0, zoom: 100, panX: 0, panY: 0, mode: 'fit', brightness: 0, contrast: 0, threshold: 128, method: store.get('ditherMethod', 'floyd'), serpentine: store.get('ditherSerpentine', true), invert: false, bits: null };
  if (D && D.METHODS.indexOf(ed.method) < 0) ed.method = 'floyd';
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
    var fileName = h('span', { className: 'meta file-name', text: t('ss.noFile') });
    var picker = h('div', { className: 'file-pick' }, h('label', { className: 'btn ghost small' }, file, t('ss.chooseImage')), fileName);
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
    function group(label, opts) {
      return h('optgroup', { label: label }, opts.map(function (o) { return h('option', { value: o[0], selected: o[0] === ed.method, text: o[1] }); }));
    }
    var method = h('select', null,
      group(t('ss.diffusion'), [['floyd', t('ss.floyd')], ['atkinson', t('ss.atkinson')], ['jarvis', t('ss.jarvis')], ['stucki', t('ss.stucki')],
        ['burkes', t('ss.burkes')], ['sierra', t('ss.sierra')], ['sierraLite', t('ss.sierraLite')]]),
      group(t('ss.pattern'), [['bayer2', t('ss.bayer', '2×2')], ['bayer4', t('ss.bayer', '4×4')], ['bayer8', t('ss.bayer', '8×8')], ['halftone', t('ss.halftone')]]),
      group(t('ss.none'), [['threshold', t('ss.thresholdOnly')]]));
    var serpentine = check(t('ss.serpentine'), ed.serpentine);
    function syncSerpentine() { serpentine.hidden = !/^(floyd|atkinson|jarvis|stucki|burkes|sierra|sierraLite)$/.test(ed.method); }
    syncSerpentine();
    serpentine.input.addEventListener('change', function () { ed.serpentine = serpentine.input.checked; store.set('ditherSerpentine', ed.serpentine); render(); });
    var fit = select([['fit', t('ss.fit')], ['fill', t('ss.fill')]], ed.mode), invert = check(t('ss.invert'), ed.invert);
    method.addEventListener('change', function () { ed.method = method.value; store.set('ditherMethod', ed.method); syncSerpentine(); render(); });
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
      ed.bits = D.dither(levels, ed.method, ed.threshold, ed.invert, ed.serpentine);
      var img = ctx.createImageData(D.W, D.H); img.data.set(D.toRgba(ed.bits)); ctx.putImageData(img, 0, 0);
    }
    function reset() { ed.zoom = 100; ed.panX = 0; ed.panY = 0; sync(); render(); }
    var dropHint = h('button', { type: 'button', className: 'eink-drop', text: t('ss.drop'), on: { click: function () { file.click(); } } });
    function loadFile(f) {
      if (!f) return;
      if (!/^image\//.test(f.type || '') && !/\.(bin|png|jpe?g|gif|webp|bmp|svg)$/i.test(f.name)) { toast(t('e.type'), true); return; }
      fileName.textContent = f.name;
      dropHint.hidden = true;
      if (/\.bin$/i.test(f.name)) {
        f.arrayBuffer().then(function (buf) {
          var bits = D.unpack(new Uint8Array(buf)), c = h('canvas', { width: D.W, height: D.H }), cc = c.getContext('2d'), im = cc.createImageData(D.W, D.H);
          im.data.set(D.toRgba(bits, [0, 0, 0], [255, 255, 255])); cc.putImageData(im, 0, 0);
          ed.pic = c; ed.rotate = 0; ed.method = 'threshold'; method.value = 'threshold'; syncSerpentine(); reset();
        }).catch(function (e) { toast(errorText(e), true); });
        return;
      }
      var url = URL.createObjectURL(f), im = new Image();
      im.onload = function () { ed.pic = im; ed.rotate = 0; reset(); URL.revokeObjectURL(url); };
      im.onerror = function () { toast(t('e.type'), true); };
      im.src = url;
    }
    file.addEventListener('change', function () { loadFile(file.files[0]); file.value = ''; });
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
    var el = card(t('ss.editor'), null,
        h('div', { className: 'ss-layout' },
          h('div', null, h('label', { text: t('ss.source') }), picker, h('div', { className: 'eink-bezel' }, preview, dropHint), h('div', { className: 'hint', text: t('ss.hint') }),
            h('div', { className: 'row', style: 'margin-top:8px' }, fit,
              h('button', { type: 'button', className: 'ghost small', text: t('ss.rotate'), on: { click: function () { ed.rotate = (ed.rotate + 90) % 360; render(); } } }),
              h('button', { type: 'button', className: 'ghost small', text: t('ss.reset'), on: { click: reset } }))),
          h('div', { className: 'ss-controls' },
            h('fieldset', null, h('legend', { text: t('ss.tone') }), field(t('ss.method'), method), serpentine, ctrlTh, ctrlBr, ctrlCo, invert),
            h('details', { className: 'ss-position' }, h('summary', { text: t('ss.position') }), ctrlZoom, ctrlPanX, ctrlPanY))),
        h('div', { className: 'ss-send' }, h('div', { className: 'grow' }, field(t('ss.dest'), dest)), send));
    el.addEventListener('dragover', function (e) { e.preventDefault(); el.classList.add('over'); });
    el.addEventListener('dragleave', function (e) { if (!el.contains(e.relatedTarget)) el.classList.remove('over'); });
    el.addEventListener('drop', function (e) { e.preventDefault(); el.classList.remove('over'); loadFile(e.dataTransfer.files[0]); });
    return { updateDest: updateDest, el: el };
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

    var panel = PANELS[name], key = null, focus = null;
    if (name === 'reader') {
      if (parts[2] !== undefined && /^\d+$/.test(parts[2])) { focus = +parts[2]; panel.dirty = true; }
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
      else if (name === 'reader') renderPanelSync(panel, readerView(key, focus), key);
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
    route();
  }, function (e) {
    view.textContent = '';
    add(view, card(t('err.generic'), null, h('p', { text: errorText(e) })));
  });
})(typeof globalThis !== 'undefined' ? globalThis : this);
