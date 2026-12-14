#include <ncurses.h>
#include <time.h>
#include <stdio.h>
#include "time2.h"

#define REFRESH_RATE 30
#define FRAME_TIME (1.0/REFRESH_RATE)

int max_y,max_x, 
    center_x, center_y, 
    MonitorHeight, InterfaceHeight,
    ch, WhichInterface;

/*state constants to make things more readable*/
#define MAIN_INTERFACE 0
#define STOP_WATCH 1

//Prototypes
void CurrTimeRefresh();
void MainInterface();
void ManageInput(int state);
void GoToRefresh(int state);
void RefreshMonitor();
void Refresh_Loop_Main(time_t now);
void Stop_Watch_Loop();
void MainInterfaceLoop();
void Interface();

//Colors
const int COLOR_GRAY = 8;

void Initialize_Colors()
{
	init_color(COLOR_GRAY, 500, 500, 500);
}

int main()
{
	time_t now = time(NULL);
	time_t PrevFrame = now;

	initscr(); /* Start curses mode */

	/*Initializes important formating stuff */
	getmaxyx(stdscr, max_y, max_x);
	start_color();

	center_x = max_x / 2;
	center_y = max_y / 2;

	MonitorHeight = center_y-5;
	InterfaceHeight = center_y;

	/*Input Configuration*/
	cbreak();
	noecho();
	nodelay(stdscr, TRUE);


	/*Initial Data*/
	Initialize_Colors();

	int textlen = snprintf(NULL, 0, "Current Time: %s", ctime(&now));
	mvprintw(MonitorHeight, center_x- (textlen / 2), "Current Time: %s", ctime(&now));
	MainInterface();

	int counter = 0;
	const int Refresh = 100000000;

	WhichInterface = MAIN_INTERFACE;

	Interface();

	return 0;
}
/*I decided to completelly separate the render loops for the main interface
 * and for the stop watch since the stop watch needs to keep some variables
 * like wheter it's currently ticking or not and I don't want to make them
 * global, that seems like a terrible ideia */
void Interface()
{
	while(true)
	{
		switch (WhichInterface)
		{
			case (MAIN_INTERFACE):
				MainInterfaceLoop();
				break;
			case (STOP_WATCH):
				Stop_Watch_Loop();
				break;
		}
	}
}

void MainInterfaceLoop()
{
	time_t now = time(NULL);
	time_t PrevFrame = now;

	int break_to = -1;

	while(true)
	{
		ch = getch();
		time_t NewTime = time(NULL);
		if (NewTime - PrevFrame >= FRAME_TIME)
		{
			PrevFrame = NewTime;
			Refresh_Loop_Main(NewTime);
		}
		if (ch == 's' || ch == 'S')
		{
			WhichInterface = STOP_WATCH;
			break;
		}
	}
}

/*Stop Watch */

void StopWatchInterface(int state);
void StopWatchConsoleRefresh(int state);
int StopWatchManageInput(int state, char ch);

void Stop_Watch_Loop()
{
	//in seconds
	double StopWatchValue = 0;
	
	time_t now;
	struct timespec PrevFrame;
	timespec_get(&PrevFrame, TIME_UTC);
	struct timespec CountingFrom = {.tv_sec = 0, .tv_nsec = 0};

	/*Stop watch states*/
	#define STOPPED 0
	#define COUNTING 1
	#define PAUSED 2

	/*ManageInput signals*/
	#define START_STOPWATCH 3

	int Input_Signal = -1;

	int StopWatchState = STOPPED;

	int textlen = snprintf(NULL, 0, "                                        ");
	mvprintw(MonitorHeight, center_x- (textlen / 2), "                                        ");

	textlen = snprintf(NULL, 0, "0:00");
	mvprintw(MonitorHeight, center_x- (textlen / 2), "0:00");

	StopWatchInterface(StopWatchState);
	while(true)
	{
		ch = getch();
		struct timespec NewTime;
		timespec_get(&NewTime, TIME_UTC);

		double diff = 
			timespec_to_sec(&NewTime)
			- timespec_to_sec(&PrevFrame);

		if (StopWatchState == COUNTING)
		{
			StopWatchValue += diff;
		}

		if (diff >= FRAME_TIME)
		{
			PrevFrame = NewTime;
			if (StopWatchState == COUNTING)
			{

				char buffer[64];

				int milsec = (int)(StopWatchValue * 1000.0);
				milsec -= (int)StopWatchValue % 1000;

				int sec = (int)(StopWatchValue) % 60;
				int min = ((int)StopWatchValue - sec) / 60;
				int hor = ((int)StopWatchValue - sec - min) / (60*60);

				snprintf(buffer, sizeof(buffer), "%d:%d:%d:%d", hor, min, sec, milsec);
				mvprintw(MonitorHeight, center_x- (textlen / 2), "%d:%d:%d:%d", hor, min, sec, milsec);
			}
		}
		
		Input_Signal = StopWatchManageInput(StopWatchState, ch);

		switch (Input_Signal)
		{
			case (START_STOPWATCH):
				timespec_get(&CountingFrom, TIME_UTC);
				StopWatchState = COUNTING;
				break;
		}
	}
}
int StopWatchManageInput(int state, char ch)
{
	#define STOPPED 0
	#define COUNTING 1
	#define PAUSED 2

	#define START_STOPWATCH 3

	switch (state)
	{
		case (STOPPED):
			if (ch ==  'S' || ch == 's')
			{
				return START_STOPWATCH;
			}	
			break;
	}
	return -1;
}

void StopWatchInterface(int state)
{
	#define STOPPED 0
	#define COUNTING 1
	#define PAUSED 2

	switch (state)
	{
		case (STOPPED):
			int textlen = snprintf(NULL, 0, "(S) Start  (Q) Quit");
			mvprintw(InterfaceHeight, center_x- (textlen / 2), "(S) Start  (Q) Quit");
			break;
	}
}


void Refresh_Loop_Main(time_t now)
{
	int textlen = snprintf(NULL, 0, "Current Time: %s", ctime(&now));
	mvprintw(MonitorHeight, center_x- (textlen / 2), "Current Time: %s", ctime(&now));
	refresh();
}

void CurrTimeRefresh()
{
	time_t now = time(NULL);

	int textlen = snprintf(NULL, 0, "Current Time: %s", ctime(&now));
	mvprintw(MonitorHeight, center_x- (textlen / 2), "Current Time: %s", ctime(&now));

	refresh(); /* Print it on to the real screen */
}

void MainInterface()
{
	int textlen = snprintf(NULL, 0, "(S) Stop-Watch");	
	mvprintw(InterfaceHeight, center_x - (textlen/2), "(S) Stop-Watch");
}

