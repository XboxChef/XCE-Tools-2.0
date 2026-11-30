object AllocateForm: TAllocateForm
  Left = 480
  Top = 200
  Width = 667
  Height = 480
  Caption = 'Allocate'
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  PixelsPerInch = 96
  TextHeight = 13
  object PageGroup: TGroupBox
    Left = 8
    Top = 9
    Width = 633
    Height = 416
    Caption = 'Allocate'
    TabOrder = 0
    object DumpGroup: TGroupBox
      Left = 376
      Top = 32
      Width = 185
      Height = 185
      Caption = 'Dump'
      TabOrder = 0
      object StartLabel: TLabel
        Left = 24
        Top = 32
        Width = 20
        Height = 13
        Caption = 'start'
      end
      object EndLabel: TLabel
        Left = 24
        Top = 64
        Width = 19
        Height = 13
        Caption = 'End'
      end
      object StatusLabel: TLabel
        Left = 120
        Top = 112
        Width = 15
        Height = 13
        Caption = 'OK'
      end
      object ProgressBar: TProgressBar
        Left = 24
        Top = 144
        Width = 145
        Height = 18
        Position = 100
      end
      object DumpStartEdit: TEdit
        Left = 64
        Top = 32
        Width = 65
        Height = 21
        CharCase = ecUpperCase
        MaxLength = 8
        TabOrder = 0
        Text = 'C0000000'
      end
      object DumpEndEdit: TEdit
        Left = 64
        Top = 64
        Width = 65
        Height = 21
        CharCase = ecUpperCase
        MaxLength = 8
        TabOrder = 1
        Text = 'E0000000'
      end
      object DumpButton: TButton
        Left = 40
        Top = 104
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Dump'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 2
        OnClick = DumpButtonClick
      end
    end
    object RegionsMemo: TMemo
      Left = 24
      Top = 40
      Width = 257
      Height = 353
      ScrollBars = ssVertical
      TabOrder = 1
    end
    object ScanButton: TButton
      Left = 288
      Top = 176
      Width = 57
      Height = 25
      Cursor = crHandPoint
      Caption = 'Scan'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 2
      OnClick = ScanButtonClick
    end
  end
  object SaveDialog: TSaveDialog
    DefaultExt = 'BIN'
    Filter = '*.BIN|*BIN'
    Left = 528
    Top = 144
  end
end
