#include <windows.h>

#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#define CLIENT_1 1
#define CLIENT_2 2
#define CLIENT_INVALID 0xff

#define MAP_FILE_ID L"mapfile_lab6"
#define MAP_FILE_MUTEX_LO_ID L"mapfile_lab6_mutex_lo"
#define MAP_FILE_MUTEX_HI_ID L"mapfile_lab6_mutex_hi"

#define DELAY 500

struct Data
{
	size_t version;

	union {
		struct
		{
			int sm_network;
			int sm_cxscreen;
			int dc_horzres;
		} c1;
		struct
		{
			int sm_cxedge;
			int sm_cyedge;
			int dc_numcolors;
		} c2;
	};
};

typedef Data TotalData[2];

int server_routine()
{
	HANDLE map_file = CreateFileMapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(TotalData), MAP_FILE_ID);
	TotalData* data = (TotalData*)MapViewOfFile(map_file, FILE_MAP_ALL_ACCESS, 0, 0, 0);

	(*data)[0] = { 0 };
	(*data)[1] = { 0 };

	HANDLE map_file_mutex_lo = CreateMutex(NULL, false, MAP_FILE_MUTEX_LO_ID);
	HANDLE map_file_mutex_hi = CreateMutex(NULL, false, MAP_FILE_MUTEX_HI_ID);

	size_t last_versions[2] = { 0, 0 };

	while (true)
	{
		std::cout << "Waiting for updates" << std::endl;

		std::cout << "[          ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[=         ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[==        ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[===       ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[====      ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[=====     ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[======    ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[=======   ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[========  ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[========= ]" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY));
		std::cout << "[==========]" << std::endl;


		std::cout << "Comparing block versions" << std::endl;

		std::cout << "=============================" << std::endl;
		WaitForSingleObject(map_file_mutex_lo, INFINITE);
		{
			size_t current_version = (*data)[0].version;
			if (current_version != last_versions[0])
			{
				std::cout << "First block changed version (" << last_versions[0] << " -> " << current_version << ")" << std::endl;
				std::cout << "Data:" << std::endl;
				std::cout << "SM_NETWORK: " << (*data)[0].c1.sm_network << std::endl;
				std::cout << "SM_CXSCREEN: " << (*data)[0].c1.sm_cxscreen << std::endl;
				std::cout << "DC_HORZRES: " << (*data)[0].c1.dc_horzres << std::endl;
			}
			else
			{
				std::cout << "First block hasn't changed version (" << last_versions[0] << ")" << std::endl;
			}

			last_versions[0] = current_version;
		}
		ReleaseMutex(map_file_mutex_lo);
		std::cout << "=============================" << std::endl;

		std::cout << "=============================" << std::endl;
		WaitForSingleObject(map_file_mutex_hi, INFINITE);
		{
			size_t current_version = (*data)[1].version;
			if (current_version != last_versions[1])
			{
				std::cout << "Second block changed version (" << last_versions[1] << " -> " << current_version << ")" << std::endl;
				std::cout << "Data:" << std::endl;
				std::cout << "SM_CXEDGE: " << (*data)[1].c2.sm_cxedge << std::endl;
				std::cout << "SM_CYEDGE: " << (*data)[1].c2.sm_cyedge << std::endl;
				std::cout << "DC_NUMCOLORS: " << (*data)[1].c2.dc_numcolors << std::endl;
			}
			else
			{
				std::cout << "Second block hasn't changed version (" << last_versions[1] << ")" << std::endl;
			}

			last_versions[1] = current_version;
		}
		ReleaseMutex(map_file_mutex_hi);
		std::cout << "=============================" << std::endl;
	}

	return 0;
}

int client1_routine(Data* data)
{
	HWND hwnd = GetConsoleWindow();
	HDC hdc = GetDC(hwnd);

	data->version += 1;
	data->c1.sm_cxscreen = GetSystemMetrics(SM_CXSCREEN);
	data->c1.sm_network = GetSystemMetrics(SM_NETWORK);
	data->c1.dc_horzres = GetDeviceCaps(hdc, HORZRES);

	return 0;
}

int client2_routine(Data* data)
{
	HWND hwnd = GetConsoleWindow();
	HDC hdc = GetDC(hwnd);

	data->version += 1;
	data->c2.sm_cxedge = GetSystemMetrics(SM_CXEDGE);
	data->c2.sm_cyedge = GetSystemMetrics(SM_CYEDGE);
	data->c2.dc_numcolors = GetDeviceCaps(hdc, NUMCOLORS);

	return 0;
}

int client_routine(int client_number)
{
	HANDLE map_file = OpenFileMapping(FILE_MAP_ALL_ACCESS, false, MAP_FILE_ID);

	HANDLE map_file_mutex_lo = OpenMutex(SYNCHRONIZE, false, MAP_FILE_MUTEX_LO_ID);
	HANDLE map_file_mutex_hi = OpenMutex(SYNCHRONIZE, false, MAP_FILE_MUTEX_HI_ID);

	TotalData* data = (TotalData*)MapViewOfFile(map_file, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(TotalData));

	int result;

	switch (client_number)
	{
	case CLIENT_1:
		WaitForSingleObject(map_file_mutex_lo, INFINITE);
		result = client1_routine(&(*data)[0]);
		ReleaseMutex(map_file_mutex_lo);
		break;
	case CLIENT_2:
		WaitForSingleObject(map_file_mutex_hi, INFINITE);
		result = client2_routine(&(*data)[1]);
		ReleaseMutex(map_file_mutex_hi);
		break;
	default:
		std::cout << "Invalid client number" << std::endl;
		result = 1;
		break;
	}

	return result;
}

int main()
{
	std::cout << "Insert 's' to start a server, insert 1-2 to start the corresponding client" << std::endl;

	std::string input;
	std::getline(std::cin, input);

	int result;

	if (input == "s")
	{
		result = server_routine();
	}
	else if (input == "1")
	{
		result = client_routine(CLIENT_1);
	}
	else if (input == "2")
	{
		result = client_routine(CLIENT_2);
	}
	else
	{
		std::cout << "Unknown operation!" << std::endl;
		result = 1;
	}

	if (result)
	{
		std::cout << "An error has occurred. Error code: " << result << std::endl;
	}

	std::cout << "Press any key to exit" << std::endl;
	getchar();

	return result;
}