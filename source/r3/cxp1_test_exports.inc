#ifdef DRI_EMULATION_TEST
__declspec(dllexport) U DriTestCXP1Address(int id) {
 switch(id) {
 case 0:return (U)&cxp1_base_8326aaa;
 case 1:return (U)&cxp1_base_8329f31;
 case 2:return (U)&cxp1_base_8342fd3;
 case 3:return (U)&cxp1_base_8345b96;
 case 4:return (U)&cxp1_base_8359c8c;
 case 5:return (U)&cxp1_base_8768259;
 case 6:return (U)&cxp1_base_8843c28;
 case 7:return (U)&cxp1_base_892d298;
 case 8:return (U)&cxp1_base_893a38d;
 case 9:return (U)&cxp1_round_adapter;
 case 10:return (U)&cxp1_move_adapter;
 case 11:return (U)&cxp1_xp_speed0;
 case 12:return (U)&cxp1_xp_speed1;
 case 13:return (U)&cxp1_xp_speed2;
 case 14:return (U)&cxp1_xp_speed3;
 case 15:return (U)&cxp1_xp_speed4;
 default:return 0;
 }
}
__declspec(dllexport) int DriTestCXP1Paired(void *m) {return cxp1_paired(m);}
#endif
