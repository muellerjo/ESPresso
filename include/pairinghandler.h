#ifndef PAIRINGHANDLER_H
#define PAIRINGHANDLER_H

#include <Arduino.h>
#include "buttonhandler.h"

class PairingHandler {
public:
  enum State { INACTIVE, WAIT_CARD, CONFIRM_CARD, BROWSING, SAVED };

  void loop();
  bool isActive()       const { return state != INACTIVE; }
  bool isWaitingCard()  const { return state == WAIT_CARD; }
  State getState()      const { return state; }

  void enterWaitCard();                      // triggered by button combo
  void enterWithCard(const String& cardID);  // triggered by unknown card
  void setCard(const String& cardID);        // card scanned while WAIT_CARD
  void handleEvent(ButtonEvent evt);

  // Display state getters (read from Core 0 display task)
  const char*   getPendingCard()  const { return pendingCard.c_str(); }
  const char*   getCurrentPath()  const { return currentPath.c_str(); }
  const String* getEntries()      const { return entries; }
  int           getEntryCount()   const { return entryCount; }
  int           getCursor()       const { return cursor; }
  int           getViewTop()      const { return viewTop; }
  bool          isAtRoot()        const { return pathDepth == 0; }

private:
  static const int MAX_ENTRIES  = 24;
  static const int MAX_DEPTH    = 8;
  static const int VISIBLE_ROWS = 4;

  State  state       = INACTIVE;
  String pendingCard = "";
  String currentPath = "/";
  String pathStack[MAX_DEPTH];
  int    pathDepth   = 0;

  String entries[MAX_ENTRIES];
  int    entryCount  = 0;
  int    cursor      = 0;   // virtual cursor: 0=back/cancel, 1=select, 2+=subdirs
  int    viewTop     = 0;   // first visible virtual index

  unsigned long savedAt = 0;

  void loadEntries();
  void enterFolder(int idx);
  void goUp();
  void confirmPairing();
  void moveCursor(int delta);
  int  virtualCount() const;
};

extern PairingHandler pairing;

#endif
