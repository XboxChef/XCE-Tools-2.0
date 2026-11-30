object Search2Form: TSearch2Form
  Left = 293
  Top = 153
  Width = 678
  Height = 510
  Caption = 'Search2Form'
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
    Height = 440
    Caption = 'Search 2'
    TabOrder = 0
    object RangeLabel: TLabel
      Left = 8
      Top = 24
      Width = 32
      Height = 13
      Caption = 'Range'
    end
    object RangeDashLabel: TLabel
      Left = 120
      Top = 24
      Width = 3
      Height = 13
      Caption = '-'
    end
    object DisplayLabel: TLabel
      Left = 488
      Top = 72
      Width = 34
      Height = 13
      Caption = 'Display'
    end
    object StatusLabel: TLabel
      Left = 160
      Top = 400
      Width = 15
      Height = 13
      Caption = 'OK'
    end
    object OneByteLabel: TLabel
      Left = 488
      Top = 272
      Width = 30
      Height = 13
      Caption = '1 Byte'
    end
    object OneByteCountLabel: TLabel
      Left = 528
      Top = 272
      Width = 81
      Height = 13
      Alignment = taCenter
      AutoSize = False
      Caption = '0'
      Color = clWhite
      ParentColor = False
    end
    object TwoBytesLabel: TLabel
      Left = 488
      Top = 296
      Width = 35
      Height = 13
      Caption = '2 Bytes'
    end
    object TwoBytesCountLabel: TLabel
      Left = 528
      Top = 296
      Width = 81
      Height = 13
      Alignment = taCenter
      AutoSize = False
      Caption = '0'
      Color = clWhite
      ParentColor = False
    end
    object FourBytesLabel: TLabel
      Left = 488
      Top = 320
      Width = 35
      Height = 13
      Caption = '4 Bytes'
    end
    object FourBytesCountLabel: TLabel
      Left = 528
      Top = 320
      Width = 81
      Height = 13
      Alignment = taCenter
      AutoSize = False
      Caption = '0'
      Color = clWhite
      ParentColor = False
    end
    object FloatLabel: TLabel
      Left = 488
      Top = 344
      Width = 23
      Height = 13
      Caption = 'Float'
    end
    object FloatCountLabel: TLabel
      Left = 528
      Top = 344
      Width = 81
      Height = 13
      Alignment = taCenter
      AutoSize = False
      Caption = '0'
      Color = clWhite
      ParentColor = False
    end
    object DoubleLabel: TLabel
      Left = 488
      Top = 368
      Width = 34
      Height = 13
      Caption = 'Double'
    end
    object DoubleCountLabel: TLabel
      Left = 528
      Top = 368
      Width = 81
      Height = 13
      Alignment = taCenter
      AutoSize = False
      Caption = '0'
      Color = clWhite
      ParentColor = False
    end
    object ProgressBar: TProgressBar
      Left = 16
      Top = 400
      Width = 128
      Height = 18
      Position = 100
    end
    object DoubleResultsMemo: TMemo
      Left = 216
      Top = 64
      Width = 257
      Height = 321
      ScrollBars = ssBoth
      TabOrder = 10
    end
    object RangeStartEdit: TEdit
      Left = 48
      Top = 24
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 0
      Text = 'C2000000'
    end
    object RangeEndEdit: TEdit
      Left = 136
      Top = 24
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 1
      Text = 'E0000000'
    end
    object SizeGroup: TGroupBox
      Left = 216
      Top = 16
      Width = 401
      Height = 41
      TabOrder = 2
      object OneByteCheck: TCheckBox
        Left = 8
        Top = 16
        Width = 57
        Height = 17
        Caption = '1 Byte'
        TabOrder = 0
      end
      object FourBytesCheck: TCheckBox
        Left = 136
        Top = 16
        Width = 57
        Height = 17
        Caption = '4 Bytes'
        Checked = True
        State = cbChecked
        TabOrder = 1
      end
      object TwoBytesCheck: TCheckBox
        Left = 72
        Top = 16
        Width = 57
        Height = 17
        Caption = '2 Bytes'
        TabOrder = 2
      end
      object FloatCheck: TCheckBox
        Left = 200
        Top = 16
        Width = 49
        Height = 17
        Caption = 'Float'
        TabOrder = 3
      end
      object XboxCheck: TCheckBox
        Left = 344
        Top = 16
        Width = 49
        Height = 17
        Caption = 'XBOX'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clPurple
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 4
      end
      object DoubleCheck: TCheckBox
        Left = 256
        Top = 16
        Width = 65
        Height = 17
        Caption = 'Double'
        TabOrder = 5
      end
    end
    object CompareGroup: TGroupBox
      Left = 16
      Top = 48
      Width = 185
      Height = 337
      TabOrder = 3
      object ExactEdit: TEdit
        Left = 88
        Top = 72
        Width = 73
        Height = 21
        CharCase = ecUpperCase
        TabOrder = 0
        Text = '3'
      end
      object ChangeByEdit: TEdit
        Left = 88
        Top = 296
        Width = 73
        Height = 21
        CharCase = ecUpperCase
        TabOrder = 1
        Text = '1'
      end
      object RangeLowEdit: TEdit
        Left = 16
        Top = 136
        Width = 65
        Height = 21
        CharCase = ecUpperCase
        TabOrder = 2
        Text = '1'
      end
      object RangeHighEdit: TEdit
        Left = 88
        Top = 136
        Width = 73
        Height = 21
        CharCase = ecUpperCase
        TabOrder = 3
        Text = '2'
      end
      object HexCheck: TCheckBox
        Left = 88
        Top = 48
        Width = 57
        Height = 17
        Caption = 'Hex'
        TabOrder = 4
      end
      object RedumpCheck: TCheckBox
        Left = 16
        Top = 48
        Width = 65
        Height = 17
        Caption = 'Re-Dump'
        Checked = True
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clNavy
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        State = cbChecked
        TabOrder = 5
      end
      object FromSearch1Check: TCheckBox
        Left = 88
        Top = 16
        Width = 89
        Height = 17
        Caption = 'From Search 1'
        Checked = True
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clNavy
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        State = cbChecked
        TabOrder = 6
      end
      object InitButton: TButton
        Left = 16
        Top = 16
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Init'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clNavy
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 7
        OnClick = InitButtonClick
      end
      object ExactButton: TButton
        Left = 16
        Top = 72
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Exact'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clGreen
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 8
        OnClick = ExactButtonClick
      end
      object ChangedButton: TButton
        Left = 16
        Top = 168
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Change'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 9
        OnClick = ChangedButtonClick
      end
      object UnchangedButton: TButton
        Left = 88
        Top = 168
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Un Change'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 10
        OnClick = UnchangedButtonClick
      end
      object IncreasedButton: TButton
        Left = 16
        Top = 200
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Inc'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 11
        OnClick = IncreasedButtonClick
      end
      object DecreasedButton: TButton
        Left = 88
        Top = 200
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Dec'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 12
        OnClick = DecreasedButtonClick
      end
      object IncreasedByButton: TButton
        Left = 16
        Top = 264
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Inc By'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 13
        OnClick = IncreasedByButtonClick
      end
      object DecreasedByButton: TButton
        Left = 88
        Top = 264
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Dec By'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 14
        OnClick = DecreasedByButtonClick
      end
      object ChangedByButton: TButton
        Left = 16
        Top = 296
        Width = 65
        Height = 25
        Cursor = crHandPoint
        Caption = 'Change By'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 15
        OnClick = ChangedByButtonClick
      end
      object RangeButton: TButton
        Left = 16
        Top = 104
        Width = 145
        Height = 25
        Cursor = crHandPoint
        Caption = 'Range'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clGreen
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 16
        OnClick = RangeButtonClick
      end
      object SameAsInitButton: TButton
        Left = 16
        Top = 232
        Width = 145
        Height = 25
        Cursor = crHandPoint
        Caption = 'Sam as Init'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 17
        OnClick = SameAsInitButtonClick
      end
    end
    object OneByteResultsMemo: TMemo
      Left = 216
      Top = 64
      Width = 257
      Height = 321
      ScrollBars = ssVertical
      TabOrder = 4
    end
    object ResultGroup: TRadioGroup
      Left = 488
      Top = 104
      Width = 105
      Height = 153
      Caption = 'Result'
      ItemIndex = 2
      Items.Strings = (
        '1 Byte'
        '2 Bytes'
        '4 Bytes'
        'Float'
        'Double')
      TabOrder = 5
      OnClick = ResultGroupClick
    end
    object DisplayEdit: TEdit
      Left = 528
      Top = 72
      Width = 65
      Height = 21
      TabOrder = 6
      Text = '300'
    end
    object TwoBytesResultsMemo: TMemo
      Left = 216
      Top = 64
      Width = 257
      Height = 321
      ScrollBars = ssVertical
      TabOrder = 7
    end
    object FloatResultsMemo: TMemo
      Left = 216
      Top = 64
      Width = 257
      Height = 321
      ScrollBars = ssBoth
      TabOrder = 9
    end
    object FourBytesResultsMemo: TMemo
      Left = 216
      Top = 64
      Width = 257
      Height = 321
      ScrollBars = ssVertical
      TabOrder = 8
    end
    object StopButton: TButton
      Left = 224
      Top = 396
      Width = 49
      Height = 25
      Cursor = crHandPoint
      Caption = 'Stop'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 11
      OnClick = StopButtonClick
    end
  end
end
