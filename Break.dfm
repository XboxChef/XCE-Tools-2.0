object BreakForm: TBreakForm
  Left = 391
  Top = 159
  Width = 670
  Height = 486
  Caption = 'BreakForm'
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object PageGroup: TGroupBox
    Left = 8
    Top = 9
    Width = 633
    Height = 416
    Caption = 'Data Breakpoint'
    TabOrder = 0
    object PlusLabel: TLabel
      Left = 416
      Top = 232
      Width = 6
      Height = 13
      Caption = '+'
    end
    object EqualsLabel: TLabel
      Left = 504
      Top = 232
      Width = 6
      Height = 13
      Caption = '='
    end
    object BreakAddressEdit: TEdit
      Left = 408
      Top = 36
      Width = 97
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 0
      Text = '82000000'
    end
    object BreakTypeCombo: TComboBox
      Left = 408
      Top = 68
      Width = 97
      Height = 21
      ItemHeight = 13
      ItemIndex = 2
      TabOrder = 1
      Text = 'READWRITE'
      Items.Strings = (
        'NONE'
        'WRITE'
        'READWRITE')
    end
    object BreakSizeCombo: TComboBox
      Left = 408
      Top = 100
      Width = 97
      Height = 21
      ItemHeight = 13
      ItemIndex = 2
      TabOrder = 2
      Text = '4 Bytes'
      Items.Strings = (
        '1 Byte'
        '2 Bytes'
        '4 Bytes')
    end
    object CurrentTypeCombo: TComboBox
      Left = 520
      Top = 36
      Width = 97
      Height = 21
      Style = csSimple
      ItemHeight = 13
      ItemIndex = 0
      TabOrder = 3
      Text = 'NONE'
      Items.Strings = (
        'NONE'
        'WRITE'
        'READWRITE'
        'EXECUTE'
        'FIXED'
        'READ')
    end
    object ChainGrid: TStringGrid
      Left = 16
      Top = 40
      Width = 305
      Height = 353
      DefaultColWidth = 24
      DefaultRowHeight = 22
      RowCount = 100
      Options = [goFixedVertLine, goFixedHorzLine, goVertLine, goHorzLine, goDrawFocusSelected, goEditing, goAlwaysShowEditor]
      ScrollBars = ssVertical
      TabOrder = 4
      OnDrawCell = ChainGridDrawCell
      ColWidths = (
        24
        63
        66
        64
        63)
    end
    object CalcBaseEdit: TEdit
      Left = 344
      Top = 228
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 5
      Text = '82000000'
    end
    object CalcOffsetEdit: TEdit
      Left = 432
      Top = 228
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 6
      Text = '0'
    end
    object CalcResultEdit: TEdit
      Left = 528
      Top = 228
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 7
      Text = '82000000'
    end
    object DoubleHexEdit: TEdit
      Left = 400
      Top = 316
      Width = 113
      Height = 21
      CharCase = ecUpperCase
      TabOrder = 8
    end
    object SetButton: TButton
      Left = 408
      Top = 136
      Width = 97
      Height = 25
      Cursor = crHandPoint
      Caption = 'Set'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 9
      OnClick = SetButtonClick
    end
    object ReadTypeButton: TButton
      Left = 520
      Top = 64
      Width = 97
      Height = 25
      Cursor = crHandPoint
      Caption = 'Read'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 10
      OnClick = ReadTypeButtonClick
    end
    object CalcButton: TButton
      Left = 440
      Top = 264
      Width = 49
      Height = 25
      Cursor = crHandPoint
      Caption = 'Calc'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 11
      OnClick = CalcButtonClick
    end
    object DoubleToHexButton: TButton
      Left = 368
      Top = 352
      Width = 89
      Height = 25
      Cursor = crHandPoint
      Caption = 'Double to Hex'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 12
      OnClick = DoubleToHexButtonClick
    end
    object HexToDoubleButton: TButton
      Left = 472
      Top = 352
      Width = 89
      Height = 25
      Cursor = crHandPoint
      Caption = 'Hex to Double'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 13
      OnClick = HexToDoubleButtonClick
    end
    object ReadChainButton: TButton
      Left = 336
      Top = 160
      Width = 49
      Height = 25
      Cursor = crHandPoint
      Caption = 'Read'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clGreen
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 14
      OnClick = ReadChainButtonClick
    end
  end
end
