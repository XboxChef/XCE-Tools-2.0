object MainForm: TMainForm
  Left = 388
  Top = 251
  BorderIcons = [biSystemMenu, biMinimize]
  BorderStyle = bsSingle
  Caption = 'XCE Tools 2.0 '
  ClientHeight = 461
  ClientWidth = 655
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  Menu = MainMenu
  Position = poDesktopCenter
  OnClose = FormClose
  OnCreate = FormCreate
  OnShow = FormShow
  PixelsPerInch = 96
  TextHeight = 13
  object MainMenu: TMainMenu
    Left = 16
    Top = 8
    object Search1Item: TMenuItem
      Caption = 'Search 1'
      OnClick = Search1ItemClick
    end
    object Search2Item: TMenuItem
      Caption = 'Search 2'
      OnClick = Search2ItemClick
    end
    object MemoryItem: TMenuItem
      Caption = 'Memory'
      OnClick = MemoryItemClick
    end
    object AllocateItem: TMenuItem
      Caption = 'Allocate'
      OnClick = AllocateItemClick
    end
    object BreakPointItem: TMenuItem
      Caption = 'BreakPoint'
      OnClick = BreakPointItemClick
    end
    object StopItem: TMenuItem
      Caption = 'Stop'
      OnClick = StopItemClick
    end
  end
end
