object MemoryForm: TMemoryForm
  Left = 362
  Top = 197
  Width = 679
  Height = 506
  Caption = 'Memory'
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
    Height = 440
    Caption = 'Memory'
    TabOrder = 0
    object AddressLabel: TLabel
      Left = 504
      Top = 24
      Width = 38
      Height = 13
      Caption = 'Address'
    end
    object MemoryGrid: TStringGrid
      Left = 24
      Top = 24
      Width = 465
      Height = 396
      ColCount = 17
      DefaultColWidth = 24
      DefaultRowHeight = 22
      RowCount = 17
      Options = [goFixedVertLine, goFixedHorzLine, goVertLine, goHorzLine, goDrawFocusSelected, goEditing]
      ParentShowHint = False
      PopupMenu = GridPopupMenu
      ShowHint = True
      TabOrder = 0
      OnDrawCell = MemoryGridDrawCell
      OnSetEditText = MemoryGridSetEditText
      RowHeights = (
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22
        22)
    end
    object AddressEdit: TEdit
      Left = 552
      Top = 24
      Width = 65
      Height = 21
      CharCase = ecUpperCase
      MaxLength = 8
      TabOrder = 1
      Text = 'C0000000'
      OnKeyUp = AddressEditKeyUp
    end
    object ConvertGroup: TGroupBox
      Left = 504
      Top = 208
      Width = 105
      Height = 185
      Caption = 'Convert'
      TabOrder = 2
      object ConvertEdit: TEdit
        Left = 16
        Top = 20
        Width = 73
        Height = 21
        CharCase = ecUpperCase
        TabOrder = 0
        OnKeyUp = AddressEditKeyUp
      end
      object HexToDecButton: TButton
        Left = 16
        Top = 80
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Hex to Dec'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 1
        OnClick = HexToDecButtonClick
      end
      object FloatToHexButton: TButton
        Left = 16
        Top = 112
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Float to Hex'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 2
        OnClick = FloatToHexButtonClick
      end
      object DecToHexButton: TButton
        Left = 16
        Top = 48
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Dec to Hex'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 3
        OnClick = DecToHexButtonClick
      end
      object HexToFloatButton: TButton
        Left = 16
        Top = 144
        Width = 73
        Height = 25
        Cursor = crHandPoint
        Caption = 'Hex to Float'
        Font.Charset = DEFAULT_CHARSET
        Font.Color = clMaroon
        Font.Height = -11
        Font.Name = 'MS Sans Serif'
        Font.Style = []
        ParentFont = False
        TabOrder = 4
        OnClick = HexToFloatButtonClick
      end
    end
    object PageUpButton: TButton
      Left = 520
      Top = 64
      Width = 57
      Height = 25
      Cursor = crHandPoint
      Caption = 'Page UP'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 3
      OnClick = PageUpButtonClick
    end
    object PageDownButton: TButton
      Left = 520
      Top = 96
      Width = 57
      Height = 25
      Cursor = crHandPoint
      Caption = 'Page DN'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 4
      OnClick = PageDownButtonClick
    end
    object ReadButton: TButton
      Left = 520
      Top = 136
      Width = 57
      Height = 25
      Cursor = crHandPoint
      Caption = 'Read'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 5
      OnClick = ReadButtonClick
    end
    object WriteButton: TButton
      Left = 520
      Top = 168
      Width = 57
      Height = 25
      Cursor = crHandPoint
      Caption = 'Write'
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clMaroon
      Font.Height = -11
      Font.Name = 'MS Sans Serif'
      Font.Style = []
      ParentFont = False
      TabOrder = 6
      OnClick = WriteButtonClick
    end
  end
  object GridPopupMenu: TPopupMenu
    Left = 544
    Top = 416
    object ToTableItem: TMenuItem
      Caption = 'To Table'
    end
  end
end
