#include "FEHLCD.h"
#include "FEHImages.h"

int main() {
	LCD.SetBackgroundColor(BLACK);
	LCD.Clear();

    FEHImage main_menu;
    main_menu.Open("assets//main_menu.png");
    main_menu.Draw(0,0);

    while(1) {
		LCD.Update();
    }

	return 0;
}
