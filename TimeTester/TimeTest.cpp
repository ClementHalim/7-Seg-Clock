#include <iostream>
#include <chrono>
#include <ctime>
#include <thread>
#include <windows.h>

void static convertToDisplayBits(char value) {
   if (value == '1') printf("0001 ");
   else if (value == '2') printf("0010 ");
   else if (value == '3') printf("0011 ");
   else if (value == '4') printf("0100 ");
   else if (value == '5') printf("0101 ");
   else if (value == '6') printf("0110 ");
   else if (value == '7') printf("0111 ");
   else if (value == '8') printf("1000 ");
   else if (value == '9') printf("1001 ");
   else printf("0000 ");
   }

int main() {
   int zero = '48';

   while (true) {
      // Get current time
      auto now = std::chrono::system_clock::now();
      std::time_t now_time = std::chrono::system_clock::to_time_t(now);

      // Convert to readable format
      std::tm localTime;
      localtime_s(&localTime, &now_time);

      char time[9];
      strftime(time, sizeof(time), "%I:%M:%S", &localTime);

      printf("%s\n", time);
      //printf("%d\n", time[7]-48);
      convertToDisplayBits(time[0]);
      convertToDisplayBits(time[1]);
      convertToDisplayBits(time[3]);
      convertToDisplayBits(time[4]);
      convertToDisplayBits(time[6]);
      convertToDisplayBits(time[7]);
      printf("\n\n");
      Sleep(1000);
      }
   }