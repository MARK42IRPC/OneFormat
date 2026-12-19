#pragma once
#include <array>
#pragma comment(lib,"gdi32.lib")

// Native dialog controls retain keyboard navigation, accessibility and validation.
// Layout coordinates are 96-DPI units. Redraw only when the visible fields change.
struct ConversionPanel {
    HWND h{};
    HFONT normal{},heading{},title{},captionFont{},symbols{};
    std::wstring target;
    HBRUSH white{};
    int dpi=96, height=0, soundY=0, sourceY=0;
    bool compact=false, video=false, image=false, extracting=false, mute=false, highContrast=false;
    unsigned mask=0;
    int px(int value)const{return MulDiv(value,dpi,96);}
    RECT rect(int x,int y,int w,int z)const{return {px(x),px(y),px(x+w),px(y+z)};}
    COLORREF ink()const{return highContrast?GetSysColor(COLOR_WINDOWTEXT):RGB(24,40,57);}
    COLORREF accent()const{return highContrast?GetSysColor(COLOR_HIGHLIGHT):RGB(35,83,199);}
    COLORREF paper()const{return highContrast?GetSysColor(COLOR_WINDOW):RGB(255,255,255);}
    void release(){for(auto font:{normal,heading,title,captionFont,symbols})if(font)DeleteObject(font);if(white)DeleteObject(white);}
    ~ConversionPanel(){release();}
    void init(HWND window,int scale){
        h=window; dpi=scale?scale:96;
        MONITORINFO area{sizeof(area)};
        if(GetMonitorInfo(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&area)){
            auto space=area.rcWork;
            int fit=std::min(MulDiv(space.right-space.left,96,580),MulDiv(space.bottom-space.top,96,610));
            dpi=std::min(dpi,std::max(72,fit));
        }
        HIGHCONTRASTW hc{sizeof(hc)};
        highContrast=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0)&&(hc.dwFlags&HCF_HIGHCONTRASTON);
        auto font=[&](int size,int weight,LPCWSTR face=L"Microsoft YaHei UI"){return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);};
        auto old=std::array<HFONT,5>{normal,heading,title,captionFont,symbols};
        symbols=font(16,FW_NORMAL,L"Segoe MDL2 Assets");
        normal=font(14,FW_NORMAL);heading=font(15,FW_BOLD);title=font(21,FW_BOLD);captionFont=font(13,FW_NORMAL);
        if(white)DeleteObject(white);white=CreateSolidBrush(paper());
        for(auto child=GetWindow(h,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
            int id=GetDlgCtrlID(child);auto f=(id==10||id>=120)?captionFont:normal;
            SendMessage(child,WM_SETFONT,WPARAM(f),FALSE);
        }
        for(auto f:old)if(f)DeleteObject(f);
        for(int i=20;i<=27;++i){SendDlgItemMessage(h,i,CB_SETITEMHEIGHT,-1,px(26));SendDlgItemMessage(h,i,CB_SETITEMHEIGHT,0,px(25));}
        mask=0;
    }
    void layout(const bool* fields,bool isVideo,bool isImage,bool extraction,bool muted,bool capture,bool animation,RECT* suggested=nullptr){
        unsigned next=(extraction?512:0)|(capture?1024:0)|(animation?2048:0);
        for(int i=0;i<9;i++)if(fields[i])next|=1u<<i;
        if(mask==next&&!suggested){
            auto badge=rect(448,25,88,38);InvalidateRect(h,&badge,TRUE);
            return;
        }
        mask=next; video=isVideo;image=isImage;extracting=extraction;mute=muted;
        MONITORINFO mi{sizeof(mi)};
        GetMonitorInfo(suggested?MonitorFromRect(suggested,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
        RECT outer{},client{};GetWindowRect(h,&outer);GetClientRect(h,&client);
        int extraW=outer.right-outer.left-client.right,extraH=outer.bottom-outer.top-client.bottom;
        compact=mi.rcWork.bottom-mi.rcWork.top<px(600)+extraH;
        const bool firstLayout=height==0;
        const int gap=compact?8:14,cardH=compact?104:118;
        const int cols=fields[1]?2:1;
        auto place=[&](int id,int x,int y,int w,int z){
            auto r=rect(x,y,w,z);SetWindowPos(GetDlgItem(h,id),nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
        };
        auto field=[&](int n,int row,int col,int count){
            int width=(476-16*(count-1))/count,x=40+col*(width+16);
            place(120+n,x,row,width,20);place(20+n,x,row+22,width,200);
        };
        for(int n=0;n<9;n++){
            EnableWindow(GetDlgItem(h,20+n),fields[n]);
            if(!fields[n]){ShowWindow(GetDlgItem(h,20+n),SW_HIDE);if(n<8)ShowWindow(GetDlgItem(h,120+n),SW_HIDE);}
        }
        place(10,88,47,350,22);
        int top=compact?78:86,dy=compact?34:42;
        const int formatCols=cols+(image&&fields[3]?1:0);
        field(0,top+dy,0,formatCols);
        if(fields[1])field(1,top+dy,1,formatCols);
        if(image&&fields[3])field(3,top+dy,cols,formatCols);
        int y=top+cardH+gap;
        if(video){
            int count=fields[2]?3:2;
            if(fields[2])field(2,y+dy,0,count);
            field(3,y+dy,count-2,count);field(4,y+dy,count-1,count);y+=cardH+gap;
        }
        for(int id:{30,31,130,131})ShowWindow(GetDlgItem(h,id),SW_HIDE);
        if(capture){
            for(int i=0;i<(animation?2:1);++i){
                int x=40+i*164,w=animation?148:476;
                place(130+i,x,y+dy,w,20);place(30+i,x,y+dy+22,w,28);
            }
            if(animation)field(4,y+dy,2,3);
            y+=cardH+gap;
        }
        soundY=y;
        if(!image&&(fields[8]||fields[7])){
            if(fields[8])place(28,412,y+(compact?7:11),103,22);
            const int count=fields[5]+fields[6]+fields[7];int col=0;
            for(int n=5;n<=7;n++)if(fields[n])field(n,y+dy,col++,count);
            y+=(mute?48:cardH)+gap;
        }
        sourceY=y;
        if(!capture)place(29,40,y+12,471,23);
        height=y+(compact?116:131);
        place(IDCANCEL,292,height-52,98,35);place(IDOK,402,height-52,132,35);
        const int w=px(556)+extraW,z=px(height)+extraH;
        int x=suggested?suggested->left:(outer.left+outer.right-w)/2;
        int t=suggested?suggested->top:firstLayout?(outer.top+outer.bottom-z)/2:outer.top;
        x=std::max<int>(mi.rcWork.left,std::min<int>(x,mi.rcWork.right-w));
        t=std::max<int>(mi.rcWork.top,std::min<int>(t,mi.rcWork.bottom-z));
        SetWindowPos(h,nullptr,x,t,w,z,SWP_NOACTIVATE|SWP_NOZORDER);
        RedrawWindow(h,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
    }
    void round(HDC dc,RECT r,COLORREF color,COLORREF border,int radius)const{
        auto b=CreateSolidBrush(color);auto p=CreatePen(PS_SOLID,1,border);
        auto oldP=SelectObject(dc,p),oldB=SelectObject(dc,b);
        RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius*2),px(radius*2));
        SelectObject(dc,oldP);SelectObject(dc,oldB);DeleteObject(b);DeleteObject(p);
    }
    void text(HDC dc,RECT r,LPCWSTR s,HFONT font,COLORREF color,UINT align=DT_LEFT)const{
        auto old=SelectObject(dc,font);SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
        DrawTextW(dc,s,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);SelectObject(dc,old);
    }
    void paint(HDC dc)const{
        RECT body{};GetClientRect(h,&body);
        auto bg=CreateSolidBrush(highContrast?paper():RGB(244,246,252));FillRect(dc,&body,bg);DeleteObject(bg);
        int top=compact?78:86,gap=compact?8:14,cardH=compact?104:118;
        auto edge=highContrast?ink():RGB(217,225,234);
        auto subdued=highContrast?ink():RGB(78,98,117);
        round(dc,rect(23,19,50,50),accent(),accent(),13);
        auto iconColor=highContrast?GetSysColor(COLOR_HIGHLIGHTTEXT):paper();
        auto pen=CreatePen(PS_SOLID,px(3),iconColor);auto old=SelectObject(dc,pen);
        for(int i:{1,-1}){
            MoveToEx(dc,px(48-i*12),px(44-5*i),nullptr);LineTo(dc,px(48+i*12),px(44-5*i));LineTo(dc,px(48+i*6),px(44-11*i));
        }
        SelectObject(dc,old);DeleteObject(pen);
        text(dc,rect(88,15,360,31),(mask&1024)?((mask&2048)?L"制作动图":L"视频截图"):image?L"图片转换":video?L"视频转换":extracting?L"提取音频":L"音频转换",title,ink());
        auto tint=highContrast?paper():RGB(227,235,255);
        round(dc,rect(450,28,84,32),tint,highContrast?ink():tint,16);
        text(dc,rect(450,28,84,32),target.c_str(),heading,highContrast?ink():accent(),DT_CENTER);
        auto group=[&](int y,int size,LPCWSTR label,LPCWSTR icon){
            round(dc,rect(22,y,512,size),paper(),edge,10);
            int line=y+(compact?8:12);
            text(dc,rect(39,line,19,23),icon,symbols,highContrast?ink():accent(),DT_CENTER);
            text(dc,rect(65,line,240,23),label,heading,ink());
        };
        group(top,cardH,image?L"格式与尺寸":L"输出设置",L"\uE713");
        if(video)group(top+cardH+gap,cardH,L"画面",L"\uE714");
        if(mask&1024)group(top+cardH+gap,cardH,(mask&2048)?L"动图范围":L"截取一帧",L"\uE916");
        if(!image&&(mask&384))group(soundY,mute?48:cardH,L"音频",mute?L"\uE74F":L"\uE767");
        round(dc,rect(22,sourceY,512,48),paper(),edge,10);
        if(mask&1024)text(dc,rect(40,sourceY,476,48),L"仅保存新文件，原视频将保留",captionFont,subdued);
        text(dc,rect(24,height-52,257,35),L"保存到原目录  ·  重名自动编号",captionFont,subdued);
    }
    INT_PTR color(HWND child,HDC dc)const{
        if(GetDlgCtrlID(child)==10){SetTextColor(dc,highContrast?ink():RGB(78,98,117));SetBkMode(dc,TRANSPARENT);
            SetDCBrushColor(dc,highContrast?paper():RGB(244,246,252));return (INT_PTR)GetStockObject(DC_BRUSH);}
        SetTextColor(dc,!highContrast&&GetDlgCtrlID(child)>=120?RGB(78,92,119):ink());SetBkColor(dc,paper());return (INT_PTR)white;
    }
    bool button(NMCUSTOMDRAW* draw)const{
        if(highContrast||(draw->hdr.idFrom!=IDOK&&draw->hdr.idFrom!=IDCANCEL)||draw->hdr.code!=NM_CUSTOMDRAW||draw->dwDrawStage!=CDDS_PREPAINT)return false;
        const auto state=draw->uItemState;
        bool primary=draw->hdr.idFrom==IDOK;
        auto fill=primary?((state&CDIS_SELECTED)?RGB(27,61,152):(state&CDIS_HOT)?RGB(48,102,225):accent())
                         :((state&CDIS_SELECTED)?RGB(220,228,246):(state&CDIS_HOT)?RGB(235,240,255):paper());
        round(draw->hdc,draw->rc,fill,primary?fill:RGB(197,208,228),8);
        text(draw->hdc,draw->rc,primary?L"开始转换":L"取消",primary?heading:normal,primary?paper():ink(),DT_CENTER);
        if(state&CDIS_FOCUS){RECT r=draw->rc;InflateRect(&r,-px(4),-px(4));DrawFocusRect(draw->hdc,&r);}return true;
    }
};
