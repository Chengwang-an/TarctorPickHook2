
#ifndef PARSER_H_
#define PARSER_H_


#include <atomic>
using std::atomic;

#define u8tou16(H,L) (uint16_t)H << 8 | L
#define u8tou32(H1,H0,L1,L0) ((uint32_t)H1 << 24) | ((uint32_t)H0 << 16) | ((uint32_t)L1 << 8) | L0
#define setting 524288;//128*4096
#define degres 8.7890625E-2
#define res 4096
#define mo std::memory_order_relaxed


namespace ParserName
{
	//uint8_t tof_dis_vol[8] = { 0x01,0x03,0x00,0x00,0x00,0x02,0xC4,0x0B };// down command
	//{01 03 04 DH DL SH SL CL CH}  up command
	struct tofpkg 
	{
		atomic<int> state{ 1 };
		atomic<int> dis{ 0 };  //cm
		atomic<int> strength{ 0 };
	};
	int tof_parser(void* pkgs, uint8_t* msg, uint16_t len);
	


	struct coderpkg
	{
		atomic<int> state{ 1 };
		atomic<int> turns{ 0 };
		atomic<double> degs{ 0 };
	};
	int coder_parser(void* pkgs, uint8_t* msg, uint16_t len);


	struct radarpkg
	{
		atomic<int> state{ 1 };
		atomic<int> dis1{ 0 }; //mm
		atomic<int> dis2{ 0 }; //mm
		atomic<int> dis3{ 0 }; //mm
		atomic<int> dis4{ 0 }; //mm
	};
	int radar_parser(void* pkgs, uint8_t* msg, uint16_t len);

	struct pushrodpkg
	{
		atomic<int> state{ 0 };
		atomic<int> pos{ 0 }; //mm
	};

	struct alarmpkg
	{
		atomic<int> state{ 0 };
	};

	struct batterypkg
	{
		atomic<int> state{ 1 };
		atomic<uint8_t> equovertemper; //2000
		atomic<uint8_t> arrstatev; //D15-D14 3201
		atomic<uint8_t> arrstategen;  //D3-D2 3201
		atomic<uint8_t> batstatetemper; //D7-D4 3200
		atomic<uint8_t> batstateoverv; //D3-D0 3200
		atomic<uint8_t> loadstateoutput; //D13-12 3202
		
		atomic<uint16_t> code3200;
		atomic<uint16_t> code3201;
		atomic<uint16_t> code3202;

		atomic<float_t> arrv;
		atomic<float_t> arrc;
		atomic<float_t> arrw;

		atomic<float_t> loadv;
		atomic<float_t> loadc;
		atomic<float_t> loadw;
		atomic<float_t>  battemper;
		atomic<float_t>  equtemper;
		atomic<float_t>  batperc;
		atomic<float_t> levelv;

		atomic<float_t>  usekwhday;
		atomic<float_t>  usekwhmonth;
		atomic<float_t>  usekwhyear;
		atomic<float_t>  usekwhtotal;

		atomic<float_t>  chargekwhday;
		atomic<float_t>  chargekwhmonth;
		atomic<float_t>  chargekwhyear;
		atomic<float_t>  chargekwhtotal;

		atomic<float_t> batv;
		atomic<float_t> batc;
	};
	int battery_parser(void* pkgs, uint8_t* msg, uint16_t len);




	struct controlpkg
	{
		//pushrod
		atomic<bool> DO1;
		//pushrod
		atomic<bool> DO2;

		//alarm
		atomic<bool> DO3;

		//tof
		atomic<bool> DO4;

		//coder
		atomic<bool> DO5;

		//radar
		atomic<bool> DO6;

	};
	int control_parser(controlpkg* pkg, uint8_t* msg, uint16_t len);

}



#endif // !PARSER_H_
