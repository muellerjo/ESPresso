#include "pairinghandler.h"
#include "sdcard.h"
#include "mappinghandler.h"
#include "audiohandler.h"

PairingHandler pairing;

// ── Helpers ───────────────────────────────────────────────────────────────────

// Virtual list: index 0 = back/cancel, index 1 = select-this, index 2+ = subdirs
int PairingHandler::virtualCount() const {
  return 2 + entryCount;
}

void PairingHandler::loadEntries() {
  entryCount = sdCard.listSubdirs(currentPath.c_str(), entries, MAX_ENTRIES);
  cursor  = 0;
  viewTop = 0;
}

void PairingHandler::moveCursor(int delta) {
  int total = virtualCount();
  cursor = (cursor + delta + total) % total;
  // Scroll view window
  if (cursor < viewTop) viewTop = cursor;
  if (cursor >= viewTop + VISIBLE_ROWS) viewTop = cursor - VISIBLE_ROWS + 1;
}

void PairingHandler::enterFolder(int subIdx) {
  if (subIdx < 0 || subIdx >= entryCount) return;
  if (pathDepth < MAX_DEPTH) pathStack[pathDepth++] = currentPath;
  if (!currentPath.endsWith("/")) currentPath += "/";
  currentPath += entries[subIdx];
  loadEntries();
}

void PairingHandler::goUp() {
  if (pathDepth > 0) {
    currentPath = pathStack[--pathDepth];
    loadEntries();
  } else {
    // At root: cancel pairing
    state = INACTIVE;
    Serial.println("Pairing abgebrochen");
  }
}

void PairingHandler::confirmPairing() {
  if (pendingCard.length() == 0) return;
  mapping.addMapping(pendingCard, currentPath);
  savedAt = millis();
  state   = SAVED;
}

// ── Public API ────────────────────────────────────────────────────────────────

void PairingHandler::enterWaitCard() {
  audio.stop();
  pendingCard = "";
  state       = WAIT_CARD;
  Serial.println("Pairing: Warte auf Karte...");
}

void PairingHandler::enterWithCard(const String& cardID) {
  audio.stop();
  pendingCard = cardID;
  state       = CONFIRM_CARD;
  Serial.printf("Pairing: Unbekannte Karte %s\n", cardID.c_str());
}

void PairingHandler::setCard(const String& cardID) {
  if (state != WAIT_CARD) return;
  pendingCard = cardID;
  currentPath = "/";
  pathDepth   = 0;
  loadEntries();
  state = BROWSING;
  Serial.printf("Pairing: Karte gesetzt %s, navigiere...\n", cardID.c_str());
}

void PairingHandler::handleEvent(ButtonEvent evt) {
  switch (state) {
    case CONFIRM_CARD:
      if (evt == BTN_PLAY_PAUSE_PRESS) {
        // Parent confirmed: open browser
        currentPath = "/";
        pathDepth   = 0;
        loadEntries();
        state = BROWSING;
      } else if (evt == BTN_NEXT_PRESS || evt == BTN_PREV_PRESS) {
        state = INACTIVE;
        Serial.println("Pairing abgebrochen");
      }
      break;

    case BROWSING:
      if (evt == BTN_NEXT_PRESS) {
        moveCursor(+1);
      } else if (evt == BTN_PREV_PRESS) {
        moveCursor(-1);
      } else if (evt == BTN_PLAY_PAUSE_PRESS) {
        if (cursor == 0) {
          goUp();                          // [← ZURÜCK] / [✗ ABBRUCH]
        } else if (cursor == 1) {
          confirmPairing();               // [★ WÄHLEN]
        } else {
          enterFolder(cursor - 2);        // real subfolder
        }
      }
      break;

    default:
      break;
  }
}

void PairingHandler::loop() {
  if (state == SAVED && millis() - savedAt >= 2000) {
    state = INACTIVE;
    Serial.println("Pairing abgeschlossen");
  }
}
