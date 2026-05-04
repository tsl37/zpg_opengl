// ------------------------------------------------------------------------------
// (Z)PG Temp, (c)2025-2026 Tomas Fabian, VSB-TUO, FEECS, Dept. of Computer Science
// 
// This template is provided exclusively for non-commercial educational use in the
// Computer Graphics I and II courses at VSB-TUO.
// ------------------------------------------------------------------------------

#include <stdio.h>
#include "Rasterizer.h"
//#include "tutorials.h"

int main()
{
	Rasterizer rasterizer(1024, 768, 45);
	printf( "(Z)PG OpenGL, (c)2025-2026 Tomas Fabian\n\n" );


	rasterizer.init();	
	rasterizer.init_shadow_map();
	rasterizer.load_maps();
	rasterizer.main_loop();
	//return tutorial_1();
	//return tutorial_4("../../data/6887/6887_allied_avenger.obj");
	//return tutorial_5();
	//return main_loop();

}
