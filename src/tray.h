void tip(){
 wcscpy(tray.szTip,paused?L"胆小图标 · 已暂停，双击恢复":L"胆小图标 · Shift 显示原桌面，右键菜单");
 tray.uFlags=NIF_TIP;Shell_NotifyIconW(NIM_MODIFY,&tray);
}
void toggle(){paused=!paused;if(paused)restore();else refresh();tip();}
UINT restartMsg;
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==restartMsg&&restartMsg)msg=WM_CLOSE;
 switch(msg){
 
 case WM_HOTKEY:if(wp==1)toggle();else DestroyWindow(h);return 0;
 case WM_APP+2:
  if(lp==WM_LBUTTONDBLCLK)toggle();
  if(lp==WM_RBUTTONUP){restore();
   HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,1,paused?L"继续躲猫猫    Ctrl+Alt+F8":L"暂停并归位    Ctrl+Alt+F8");
   AppendMenuW(menu,MF_STRING|(rangeMode==2?MF_CHECKED:0),2,L"全员大逃亡");
   AppendMenuW(menu,MF_SEPARATOR,0,0);AppendMenuW(menu,MF_STRING,3,L"退出并归位    Ctrl+Alt+F9");
   POINT p;GetCursorPos(&p);SetForegroundWindow(h);
   int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,h,nullptr);
   DestroyMenu(menu);if(cmd==1)toggle();if(cmd==2){motion.clear();rangeMode=3-rangeMode;}if(cmd==3)DestroyWindow(h);
  }return 0;
 case WM_DISPLAYCHANGE:case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_ENDSESSION:if(wp)restore();return 0;
 case WM_DESTROY:KillTimer(h,1);restore();Shell_NotifyIconW(NIM_DELETE,&tray);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
