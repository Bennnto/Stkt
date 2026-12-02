import ply.yacc as yacc
from lexicals import lexer, tokens
from astnodes import (
    Program_Node,
    Int_Node,
    Str_Node,
    Float_Node,
    Bool_Node,
    Char_Node,
    Ident_Node,
    Annassign_Node,
    Type_Node,
    Assign_Node,
    Ifelse_Node,
    Parameter_Node,
    Procedure_Node,
    While_Node,
    Lambda_Node,
    Binaryops_Node,
    For_Node,
    Call_Node,
    Ternary_Node,
    Cast_Node,
    Return_Node,
    Unaryops_Node,
    Const_Node,
    Break_Node,
    Continue_Node,
    Onscreen_Node,
    Scan_Node,
    Arraydecl_Node,
    Arrayliteral_Node,
    InterpolatedStr_Node,
    Indexaccess_Node,
    Indexassign_Node,
    Case_Node,
    Match_Node,
    Loop_Node,
    Step_Node,
    Field_Node,
    Typedecl_Node,
    Typeaccess_Node,
    Sync_Node,
    Export_Node,
    SliceDecl_Node,
    Append_Node,
    Pop_Node,
    Len_Node,
    Isok_Node,
    SliceAccess_Node,
    Or_Node,
    Maptype_Node,
    Mapliteral_Node,
    Mapitem_Node,
    Forin_Node,
    Enum_Node,

)

def track_pos(node, p, idx=1):
    if node is not None and hasattr(p, 'slice') and len(p.slice) > idx:
        try:
            node.lineno = p.lineno(idx)
            lexpos = p.lexpos(idx)
            if hasattr(p.lexer, 'lexdata') and p.lexer.lexdata:
                last_nl = p.lexer.lexdata.rfind('\n', 0, lexpos)
                node.col_offset = (lexpos + 1) if last_nl < 0 else (lexpos - last_nl)
        except Exception:
            pass
    return node

#-----------------------------------
# PRECEDENCE
#-----------------------------------

precedence = (
    ("left", "OR"),
    ("left", "AND"),
    ("left", "BIT_OR"),
    ("left", "BIT_XOR"),
    ("left", "BIT_AND"),
    ("left", "NE", "EQ"),
    ("left", "GT", "LT", "GE", "LE", "LSHFT", "RSHFT"),
    ("left", "ADD", "SUB"),
    ("left", "MUL", "DIV", "MOD"),
    ("left", "DOT"),
    ("right", "NOT", "BIT_NOT", "UMINUS", "CAST"),
    ("left", "LBRACKET"),
)

#-----------------------------------
# PROGRAM AND STATEMENTS
#-----------------------------------

def p_program(p):
    '''program : statements'''
    p[0] = track_pos(Program_Node(statements=p[1]), p, 1)

def p_block(p):
    '''block : LBRACE statements RBRACE'''
    p[0] = p[2]

def p_statement(p):
    '''statement : expression
                 | annassign_stmt
                 | reassign_stmt
                 | if_else_stmt
                 | procedure_stmt
                 | while_stmt
                 | for_stmt
                 | return_stmt
                 | constant_stmt
                 | break_stmt
                 | continue_stmt
                 | onscreen_stmt
                 | array_decl
                 | index_assign_stmt
                 | match_stmt
                 | loop_stmt
                 | typedef_decl_stmt
                 | sync_stmt
                 | export_stmt
                 | append_stmt
                 | enum_decl_stmt'''
    p[0] = p[1]

def p_statements(p):
    '''statements : statements statement
                  | empty'''
    if len(p) == 2 :
        p[0] = []
    else :
        p[0] = p[1] + [p[2]]

#-----------------------------------
# TYPE AND LITERAL
#-----------------------------------
def p_primitive_type(p):
    '''primitive_type : I8
                      | I16
                      | I32
                      | I64
                      | U8
                      | U16
                      | U32
                      | U64
                      | F32
                      | F64
                      | STR_TYPE
                      | INT_TYPE
                      | BOOL_TYPE
                      | CHAR_TYPE
                      | FLT_TYPE
                      | VOID'''
    p[0] = track_pos(Type_Node(type_name=p[1]), p, 1)

def p_type(p):
    '''type : primitive_type
            | IDENT
            | LBRACKET type RBRACKET
            | STR_TYPE LBRACKET INT RBRACKET
            | HMAP LBRACKET type COLON type RBRACKET'''
    if len(p) == 2:
        if isinstance(p[1], Type_Node):
            p[0] = p[1]
        else:
            p[0] = track_pos(Type_Node(type_name=p[1]), p, 1)
    elif len(p) == 5 :
        p[0] = track_pos(Type_Node(type_name=p[1], size=p[3]), p, 1)
    elif len(p) == 7 :
        p[0] = track_pos(Maptype_Node(key_type=p[3], val_type=p[5]), p, 1)
    else:
        inner = p[2].type_name if hasattr(p[2], "type_name") else str(p[2])
        p[0] = track_pos(Type_Node(type_name=f"[{inner}]"), p, 1)

import re

def _parse_interpolated_string(raw_str):
    pattern = re.compile(r"\{([^{}\n]+)\}")
    parts = []
    last_idx = 0
    has_expr = False
    sub_lexer = lexer.clone()
    for m in pattern.finditer(raw_str):
        has_expr = True
        if m.start() > last_idx:
            parts.append(Str_Node(value=raw_str[last_idx:m.start()]))
        expr_text = m.group(1).strip()
        try:
            sub_ast = parser.parse(expr_text, lexer=sub_lexer)
            if sub_ast and sub_ast.statements:
                stmt = sub_ast.statements[0]
                if type(stmt).__name__ in ('Annassign_Node', 'Assign_Node', 'Procedure_Node', 'Ifelse_Node', 'While_Node', 'For_Node', 'Return_Node', 'Const_Node', 'Break_Node', 'Continue_Node', 'Typedecl_Node', 'Sync_Node', 'Export_Node'):
                    parts.append(Str_Node(value=m.group(0)))
                else:
                    parts.append(stmt)
            else:
                parts.append(Str_Node(value=m.group(0)))
        except Exception:
            parts.append(Str_Node(value=m.group(0)))
        last_idx = m.end()
    if last_idx < len(raw_str):
        parts.append(Str_Node(value=raw_str[last_idx:]))
    return parts if has_expr else None

def p_literals(p):
    '''expression : STR
                  | INT
                  | FLT
                  | CHAR
                  | TRUE
                  | FALSE'''
    tok_type = p.slice[1].type
    if tok_type == "INT":
        p[0] = track_pos(Int_Node(value=int(p[1])), p, 1)
    elif tok_type == "FLT":
        p[0] = track_pos(Float_Node(value=float(p[1])), p, 1)
    elif tok_type == "STR":
        raw_val = p[1]
        if "{" in raw_val and "}" in raw_val:
            interp_parts = _parse_interpolated_string(raw_val)
            if interp_parts is not None:
                p[0] = track_pos(InterpolatedStr_Node(parts=interp_parts), p, 1)
            else:
                p[0] = track_pos(Str_Node(value=raw_val), p, 1)
        else:
            p[0] = track_pos(Str_Node(value=raw_val), p, 1)
    elif tok_type == "CHAR":
        p[0] = track_pos(Char_Node(value=p[1]), p, 1)
    elif tok_type == "TRUE":
        p[0] = track_pos(Bool_Node(value=True), p, 1)
    elif tok_type == "FALSE":
        p[0] = track_pos(Bool_Node(value=False), p, 1)

def p_expr_ident(p):
    '''expression : IDENT'''
    p[0] = track_pos(Ident_Node(ident=p[1]), p, 1)

def p_expr_group(p):
    '''expression : LPAREN expression RPAREN'''
    p[0] = p[2]

def p_expr_call(p):
    '''expression : call_stmt'''
    p[0] = p[1]

def p_expr_ternary(p):
    '''expression : expression TERNARY expression COLON expression'''
    p[0] = track_pos(Ternary_Node(cond=p[1], true_block=p[3], false_block=p[5]), p, 2)

def p_expr_cast(p):
    '''expression : LPAREN primitive_type RPAREN expression %prec CAST'''
    p[0] = track_pos(Cast_Node(target_type=p[2], value=p[4]), p, 1)

#-----------------------------------
# BINARY and UNARY OPERATORS
#-----------------------------------

def p_expr_binop(p):
    '''expression : expression ADD expression
                  | expression SUB expression
                  | expression MUL expression
                  | expression DIV expression
                  | expression MOD expression
                  | expression EQ expression
                  | expression NE expression
                  | expression LT expression
                  | expression LE expression
                  | expression GT expression
                  | expression GE expression
                  | expression AND expression
                  | expression OR expression
                  | expression BIT_AND expression
                  | expression BIT_OR expression
                  | expression BIT_XOR expression
                  | expression LSHFT expression
                  | expression RSHFT expression'''
    p[0] = track_pos(Binaryops_Node(left=p[1], op=p[2], right=p[3]), p, 2)

def p_expr_unary(p):
    '''expression : SUB expression %prec UMINUS
                  | NOT expression
                  | BIT_NOT expression'''
    p[0] = track_pos(Unaryops_Node(operand=p[2], op=p[1]), p, 1)

#-----------------------------------
# REASSIGNMENT
#-----------------------------------

def p_reassign_stmt(p):
    '''reassign_stmt : IDENT ASSIGN expression'''
    p[0] = track_pos(Assign_Node(ident=p[1], value=p[3]), p, 1)

#-----------------------------------
# TYPE ANNOTATED ASSIGNMENT
#-----------------------------------

def p_annassign_stmt(p):
    '''annassign_stmt : LET IDENT COLON type ASSIGN expression
                     | LET IDENT COLON IDENT ASSIGN expression
                     | LET IDENT COLON LBRACKET type RBRACKET ASSIGN expression
                     | LET IDENT COLON LBRACKET type RBRACKET
                     | LET IDENT ASSIGN expression'''
    if len(p) == 7:
        p[0] = track_pos(Annassign_Node(ident=p[2], type_name=p[4], value=p[6]), p, 2)
    elif len(p) == 9:
        p[0] = track_pos(SliceDecl_Node(ident=p[2], elem_type=p[5], elements=p[8]), p, 2)
    elif len(p) == 7 and p[3] == ':' and p[4] == '[':
        p[0] = track_pos(SliceDecl_Node(ident=p[2], elem_type=p[5], elements=None), p, 2)
    else:
        p[0] = track_pos(Annassign_Node(ident=p[2], type_name=None, value=p[4]), p, 2)

#-----------------------------------
# PROCEDURE & PARAMS
#-----------------------------------

def p_procedure_stmt(p):
    '''procedure_stmt : PROCEDURE IDENT COLON type LPAREN param_lists RPAREN block
                      | EXPORT PROCEDURE IDENT COLON type LPAREN param_lists RPAREN block'''
    if len(p) == 9 :
        p[0] = track_pos(Procedure_Node(ident=p[2], return_type=p[4], param=p[6], body=p[8], is_exported=False), p, 2)
    else:
        p[0] = track_pos(Procedure_Node(ident=p[3], return_type=p[5], param=p[7], body=p[9], is_exported=True), p, 3)

def p_param(p):
    '''param : IDENT COLON type'''
    p[0] = track_pos(Parameter_Node(ident=p[1], type_name=p[3]), p, 1)

def p_param_list(p):
    '''param_lists : param
                   | param_lists COMMA param
                   | empty'''
    if len(p) == 2 and p[1] != [] :
        p[0] = [p[1]]
    elif len(p) == 4:
        p[0] = p[1] + [p[3]]
    else:
        p[0] = []

#-----------------------------------
# IF_ELSE
#-----------------------------------
def p_if_else_stmt(p):
    '''if_else_stmt : IF expression block ELSE block
                    | IF expression block ELSE if_else_stmt
                    | IF expression block'''
    if len(p) == 6:
        else_branch = p[5] if isinstance(p[5], list) else [p[5]]
        p[0] = track_pos(Ifelse_Node(if_cond=p[2], if_body=p[3], else_body=else_branch), p, 1)
    else:
        p[0] = track_pos(Ifelse_Node(if_cond=p[2], if_body=p[3], else_body=None), p, 1)

#-----------------------------------
# WHILE
#-----------------------------------
def p_while_stmt(p):
    '''while_stmt : WHILE expression block'''
    p[0] = track_pos(While_Node(cond=p[2], body=p[3]), p, 1)

#-----------------------------------
# LAMBDA
#-----------------------------------
def p_expr_lambda(p):
    '''expression : LAMBDA COLON type LPAREN param_lists RPAREN block'''
    p[0] = track_pos(Lambda_Node(param=p[5], return_type=p[3], body=p[7]), p, 1)

#-----------------------------------
# FOR
#-----------------------------------
def p_for_stmt(p):
    '''for_stmt : FOR expression SEMICOLON expression SEMICOLON expression block
                | FOR expression block
                | FOR IDENT IN expression block'''
    if len(p) == 8 :
        p[0] = track_pos(For_Node(init=p[2], cond=p[4], iter=p[6], body=p[7]), p, 1)
    elif len(p) == 4 :
        p[0] = track_pos(For_Node(cond=p[2], body=p[3]), p, 1)
    elif len(p) == 6 :
        p[0] = track_pos(Forin_Node(ident=p[2], iter=p[4], body=p[5]), p, 1)

#-----------------------------------
# CALL & ARGUMENTS
#-----------------------------------
def p_call_stmt(p):
    '''call_stmt : IDENT LPAREN arg_list RPAREN'''
    p[0] = track_pos(Call_Node(ident=p[1], args=p[3]), p, 1)

def p_argument(p):
    '''argument : expression'''
    p[0] = p[1]

def p_arg_list(p):
    '''arg_list : argument
                | arg_list COMMA argument
                | empty'''
    if len(p) == 2 and p[1] != [] :
        p[0] = [p[1]]
    elif len(p) == 4:
        p[0] = p[1] + [p[3]]
    else:
        p[0] = []

#-----------------------------------
# RETURN
#-----------------------------------
def p_return_stmt(p):
    '''return_stmt : RETURN expression
                   | RETURN'''
    if len(p) == 3:
        p[0] = track_pos(Return_Node(value=p[2]), p, 1)
    else:
        p[0] = track_pos(Return_Node(value=None), p, 1)

#-----------------------------------
# CONSTANT
#-----------------------------------
def p_expr_constant(p):
    '''constant_stmt : CONST type IDENT ASSIGN expression
                     | CONST IDENT COLON type ASSIGN expression'''
    if len(p) == 6:
        p[0] = track_pos(Const_Node(ident=p[3], type_name=p[2], value=p[5]), p, 3)
    else:
        p[0] = track_pos(Const_Node(ident=p[2], type_name=p[4], value=p[6]), p, 2)

#-----------------------------------
# BREAK AND CONTINUE
#-----------------------------------
def p_break_stmt(p):
    '''break_stmt : BREAK'''
    p[0] = track_pos(Break_Node(), p, 1)

def p_continue_stmt(p):
    '''continue_stmt : CONTINUE'''
    p[0] = track_pos(Continue_Node(), p, 1)

#-----------------------------------
# ONSCREEN
#-----------------------------------
def p_onscreen_stmt(p):
    '''onscreen_stmt : ONSCREEN expression'''
    p[0] = track_pos(Onscreen_Node(value=p[2]), p, 1)

#-----------------------------------
# SCAN
#-----------------------------------
def p_expr_scan(p):
    '''expression : ONKEY COLON type
                  | ONKEY LPAREN type RPAREN
                  | ONKEY LPAREN expression COMMA type RPAREN
                  | SCAN COLON type
                  | SCAN LPAREN type RPAREN
                  | SCAN LPAREN expression COMMA type RPAREN'''
    if len(p) == 4:
        p[0] = track_pos(Scan_Node(target_type=p[3]), p, 1)
    elif len(p) == 5:
        p[0] = track_pos(Scan_Node(target_type=p[3]), p, 1)
    else:
        p[0] = track_pos(Scan_Node(prompt=p[3], target_type=p[5]), p, 1)

#-----------------------------------
# ARRAY AND INDEX
#-----------------------------------
def p_element(p):
    '''element : expression'''
    p[0] = p[1]

def p_elements(p):
    '''elements : element
                | elements COMMA element
                | empty'''
    if len(p) == 2 and p[1] != []:
        p[0] = [p[1]]
    elif len(p) == 4:
        p[0] = p[1] + [p[3]]
    else:
        p[0] = []

def p_array_decl(p):
    '''array_decl : LET IDENT LBRACKET expression RBRACKET COLON type ASSIGN expression
                  | LET IDENT LBRACKET expression RBRACKET COLON type'''
    if len(p) == 10:
        p[0] = track_pos(Arraydecl_Node(ident=p[2], size=p[4], type_name=p[7], elements=p[9]), p, 2)
    else:
        p[0] = track_pos(Arraydecl_Node(ident=p[2], size=p[4], type_name=p[7], elements=None), p, 2)

def p_expr_array_literal(p):
    '''expression : LBRACKET elements RBRACKET'''
    p[0] = track_pos(Arrayliteral_Node(elements=p[2]), p, 1)

def p_expr_index_access(p):
    '''expression : expression LBRACKET expression RBRACKET'''
    p[0] = track_pos(Indexaccess_Node(array=p[1], index=p[3]), p, 1)

def p_index_assign_stmt(p):
    '''index_assign_stmt : expression LBRACKET expression RBRACKET ASSIGN expression'''
    ident = p[1].ident if hasattr(p[1], 'ident') else str(p[1])
    p[0] = track_pos(Indexassign_Node(ident=ident, index=p[3], value=p[6]), p, 1)

#-----------------------------------
# MATCH AND CASE
#-----------------------------------

def p_case(p):
    '''case : CASE expression block
            | DEFAULT block
            | CASE DEFAULT block'''
    if len(p) == 4:
        if p[2] == "_" or p[2] == "default":
            p[0] = track_pos(Case_Node(body=p[3], target=None), p, 1)
        else:
            p[0] = track_pos(Case_Node(body=p[3], target=p[2]), p, 1)
    else:
        p[0] = track_pos(Case_Node(body=p[2], target=None), p, 1)

def p_cases(p):
    '''cases : case
             | cases case'''
    if len(p) == 3:
        p[0] = p[1] + [p[2]]
    else :
        p[0] = [p[1]]

def p_match_stmt(p):
    '''match_stmt : MATCH expression LBRACE cases RBRACE'''
    p[0] = track_pos(Match_Node(cond=p[2], cases=p[4]), p, 1)

#-----------------------------------
# LOOP AND STEP
#-----------------------------------

def p_step(p) :
    '''step : STEP expression'''
    p[0] = track_pos(Step_Node(value=p[2]), p, 1)

def p_loop_stmt(p):
    '''loop_stmt : LOOP expression block
                | LOOP expression step block'''
    if len(p) == 4:
        p[0] = track_pos(Loop_Node(time=p[2], body=p[3]), p, 1)
    else:
        p[0] = track_pos(Loop_Node(time=p[2], body=p[4], step=p[3]), p, 1)

#-----------------------------------
# TYPE DEFINITION AND FIELDS
#-----------------------------------
def p_field(p):
    '''field : IDENT COLON type'''
    p[0] = track_pos(Field_Node(ident=p[1], type_name=p[3]), p, 1)

def p_fields(p):
    '''fields : field
             | fields COMMA field
             | fields COMMA'''
    if len(p) == 2:
        p[0] = [p[1]]
    elif len(p) == 3:
        p[0] = p[1]
    else:
        p[0] = p[1] + [p[3]]

def p_typedef_decl_stmt(p):
    '''typedef_decl_stmt : TYPE_DEF IDENT LBRACE fields RBRACE'''
    p[0] = track_pos(Typedecl_Node(ident=p[2], field=p[4]), p, 2)

def p_enum_variants(p):
    '''enum_variants : IDENT
                     | enum_variants COMMA IDENT
                     | enum_variants COMMA'''
    if len(p) == 2:
        p[0] = [p[1]]
    elif len(p) == 3:
        p[0] = p[1]
    else:
        p[0] = p[1] + [p[3]]

def p_enum_decl_stmt(p):
    '''enum_decl_stmt : ENUM IDENT LBRACE enum_variants RBRACE'''
    p[0] = track_pos(Enum_Node(ident=p[2], variants=p[4]), p, 1)

def p_typeaccess_expr(p):
    '''expression : IDENT DOT expression %prec DOT'''
    p[0] = track_pos(Typeaccess_Node(ident=p[1], target=p[3]), p, 1)

#-----------------------------------
# SYNC & EXPORT
#-----------------------------------

def p_export_stmt(p):
    '''export_stmt : EXPORT IDENT'''
    p[0] = track_pos(Export_Node(decl=p[2]), p, 1)

def p_append_stmt(p):
    '''append_stmt : APPEND LPAREN expression COMMA expression RPAREN'''
    p[0] = track_pos(Append_Node(array=p[3], value=p[5]), p, 1)

def p_expr_pop(p):
    '''expression : POP LPAREN expression RPAREN'''
    p[0] = track_pos(Pop_Node(array=p[3]), p, 1)

def p_expr_len(p):
    '''expression : LEN LPAREN expression RPAREN'''
    p[0] = track_pos(Len_Node(array=p[3]), p, 1)

def p_sync_stmt(p):
    '''sync_stmt : SYNC expression
                 | SYNC expression AS IDENT'''
    if len(p) == 3:
        # http and ws export names such as close and send that clash with C and
        # with each other, so they are always namespaced
        name = str(getattr(p[2], "value", p[2])).strip('"')
        p[0] = track_pos(Sync_Node(m_path=p[2], alias=name if name in ("http", "ws") else None), p, 1)
    else:
        p[0] = track_pos(Sync_Node(m_path=p[2], alias=p[4]), p, 1)

#-----------------------------------
# ERROR HANDLING
#-----------------------------------
def p_expr_slice_access(p):
    '''expression : expression LBRACKET expression DOTDOT expression RBRACKET'''
    p[0] = track_pos(SliceAccess_Node(target=p[1], start=p[3], end=p[5]), p, 1)

def p_expr_isok(p):
    '''expression : expression DOT ISOK_Q LPAREN expression RPAREN'''
    p[0] = track_pos(Isok_Node(expr=p[1], msg=p[5]), p, 2)

def p_expr_or(p):
    '''expression : expression DOT OR LPAREN expression RPAREN'''
    p[0] = track_pos(Or_Node(expr=p[1], fallback=p[5]), p, 2)

#-----------------------------------
# HMAP
#-----------------------------------

def p_expr_map_literal(p):
    '''expression : LBRACE map_item_list RBRACE'''
    p[0] = track_pos(Mapliteral_Node(items=p[2]), p, 1)

def p_map_item(p):
    '''map_item : expression COLON expression'''
    p[0] = track_pos(Mapitem_Node(key=p[1], value=p[3]), p, 1)

def p_map_item_list(p):
    '''map_item_list : map_item
                     | map_item_list COMMA map_item
                     | empty'''
    if len(p) == 2 and p[1] is not None :
        p[0] = [p[1]]
    elif len(p) == 4 :
        p[0] = p[1] + [p[3]]
    else :
        p[0] = []

#-----------------------------------
# OTHERs
#-----------------------------------
def p_empty(p):
    '''empty : '''
    p[0] = []

def p_error(p):
    if p:
        token = p.value
        last_nl = p.lexer.lexdata.rfind('\n', 0, p.lexpos)
        column = (p.lexpos + 1) if last_nl < 0 else (p.lexpos - last_nl)

        raise SyntaxError(
            f"Unexpected token '{token}'", (None, p.lineno, column, None)
        )
    else :
        raise SyntaxError("Unexpected end of file!")

#-----------------------------------
# PARSER
#-----------------------------------
parser = yacc.yacc(errorlog=yacc.NullLogger())

_orig_parse = parser.parse

def parse_with_tracking(text, *args, **kwargs):
    if "tracking" not in kwargs:
        kwargs["tracking"] = True
    return _orig_parse(text, *args, **kwargs)

parser.parse = parse_with_tracking
