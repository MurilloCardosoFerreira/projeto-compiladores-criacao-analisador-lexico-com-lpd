/*
Analisador léxico para a linguagem LPD (Linguagem de Programação Didática)
Baseado na especificação do PDF e no exemplo fornecido.
*/

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

// Tipos de átomos reconhecidos
typedef enum {
    ERRO,
    IDENTIFICADOR,
    NUMERO_INT,
    NUMERO_FLOAT,
    TIPO,
    DELIMITADOR,
    OPERADOR,
    STRING,
    CARACTERE,
    COMENTARIO,
    PALAVRA_RESERVADA,
    EOS // fim de buffer
} TAtomo;

// Informações do átomo
typedef struct {
    TAtomo atomo;
    int linha;
    char lexema[64];
    int atributo_int;
    float atributo_float;
} TInfoAtomo;

// Palavras reservadas da LPD
const char *palavras_reservadas[] = {
    "int", "float", "char", "if", "else", "for", "while", "repeat", "until", "read", "write", "procedure", "function", "return"
};
const int n_palavras_reservadas = sizeof(palavras_reservadas)/sizeof(palavras_reservadas[0]);

// Delimitadores
const char delimitadores[] = "(){}[],;";

// Operadores
const char *operadores[] = {"<-", "+", "-", "*", "/", "==", "!=", "<", ">", "<=", ">="};
const int n_operadores = sizeof(operadores)/sizeof(operadores[0]);

// Variáveis globais
char *strAtomo[] = {"ERRO", "IDENTIFICADOR", "NUMERO_INT", "NUMERO_FLOAT", "TIPO", "DELIMITADOR", "OPERADOR", "STRING", "CARACTERE", "COMENTARIO", "PALAVRA_RESERVADA", "EOS"};
int contaLinha = 1;
char *entrada = NULL;

// Funções
TInfoAtomo obter_atomo();
TInfoAtomo reconhece_num();
TInfoAtomo reconhece_id_ou_palavra();
TInfoAtomo reconhece_delimitador();
TInfoAtomo reconhece_operador();
TInfoAtomo reconhece_string();
TInfoAtomo reconhece_caractere();
TInfoAtomo reconhece_comentario();

// Função para verificar se é palavra reservada
int eh_palavra_reservada(const char *lexema) {
    for (int i = 0; i < n_palavras_reservadas; i++) {
        if (strcmp(lexema, palavras_reservadas[i]) == 0)
            return 1;
    }
    return 0;
}

int main(void) {
    FILE *fin = fopen("entrada.lpd", "r");
    FILE *fout = fopen("saida.tokens", "w");
    if (!fin) {
        printf("Erro ao abrir arquivo de entrada!\n");
        return 1;
    }
    if (!fout) {
        printf("Erro ao abrir arquivo de saída!\n");
        fclose(fin);
        return 1;
    }
    // Lê todo o arquivo de entrada para buffer
    fseek(fin, 0, SEEK_END);
    long fsize = ftell(fin);
    fseek(fin, 0, SEEK_SET);
    char *buffer = malloc(fsize + 1);
    fread(buffer, 1, fsize, fin);
    buffer[fsize] = '\0';
    entrada = buffer;
    TInfoAtomo info_atm;
    do {
        info_atm = obter_atomo();
        fprintf(fout, "%03d# %s | %s", info_atm.linha, strAtomo[info_atm.atomo], info_atm.lexema);
        if (info_atm.atomo == NUMERO_INT)
            fprintf(fout, " | %d", info_atm.atributo_int);
        if (info_atm.atomo == NUMERO_FLOAT)
            fprintf(fout, " | %.2f", info_atm.atributo_float);
        fprintf(fout, "\n");
    } while (info_atm.atomo != ERRO && info_atm.atomo != EOS);
    fprintf(fout, "fim de analise lexica\n");
    fclose(fin);
    fclose(fout);
    free(buffer);
    return 0;
}

TInfoAtomo obter_atomo() {
    TInfoAtomo info_atomo;
    info_atomo.atomo = ERRO;
    info_atomo.lexema[0] = '\0';
    // Eliminar delimitadores de espaço
    while (*entrada == ' ' || *entrada == '\n' || *entrada == '\r' || *entrada == '\t') {
        if (*entrada == '\n')
            contaLinha++;
        entrada++;
    }
    if (*entrada == '\0') {
        info_atomo.atomo = EOS;
        strcpy(info_atomo.lexema, "<EOF>");
        info_atomo.linha = contaLinha;
        return info_atomo;
    }
    if (isdigit(*entrada)) {
        return reconhece_num();
    } else if (isalpha(*entrada) || *entrada == '_') {
        return reconhece_id_ou_palavra();
    } else if (strchr(delimitadores, *entrada)) {
        return reconhece_delimitador();
    } else if (*entrada == '"') {
        return reconhece_string();
    } else if (*entrada == '\'') {
        return reconhece_caractere();
    } else if (*entrada == '{') {
        return reconhece_comentario();
    } else {
        // Tenta reconhecer operador
        TInfoAtomo op = reconhece_operador();
        if (op.atomo != ERRO)
            return op;
        // Se não reconheceu nada
        entrada++;
        info_atomo.atomo = ERRO;
        strcpy(info_atomo.lexema, "<ERRO>");
        info_atomo.linha = contaLinha;
        return info_atomo;
    }
}

TInfoAtomo reconhece_num() {
    TInfoAtomo info_num;
    info_num.atomo = NUMERO_INT;
    info_num.lexema[0] = '\0';
    char *ini = entrada;
    int tem_ponto = 0;
    while (isdigit(*entrada) || (!tem_ponto && *entrada == '.')) {
        if (*entrada == '.') tem_ponto = 1;
        entrada++;
    }
    int len = entrada - ini;
    strncpy(info_num.lexema, ini, len);
    info_num.lexema[len] = '\0';
    if (tem_ponto) {
        info_num.atomo = NUMERO_FLOAT;
        info_num.atributo_float = atof(info_num.lexema);
    } else {
        info_num.atributo_int = atoi(info_num.lexema);
    }
    info_num.linha = contaLinha;
    return info_num;
}

TInfoAtomo reconhece_id_ou_palavra() {
    TInfoAtomo info_id;
    info_id.atomo = IDENTIFICADOR;
    info_id.lexema[0] = '\0';
    char *ini = entrada;
    while (isalnum(*entrada) || *entrada == '_') entrada++;
    int len = entrada - ini;
    strncpy(info_id.lexema, ini, len);
    info_id.lexema[len] = '\0';
    if (eh_palavra_reservada(info_id.lexema)) {
        info_id.atomo = PALAVRA_RESERVADA;
    }
    info_id.linha = contaLinha;
    return info_id;
}

TInfoAtomo reconhece_delimitador() {
    TInfoAtomo info_delim;
    info_delim.atomo = DELIMITADOR;
    info_delim.lexema[0] = *entrada;
    info_delim.lexema[1] = '\0';
    entrada++;
    info_delim.linha = contaLinha;
    return info_delim;
}

TInfoAtomo reconhece_operador() {
    TInfoAtomo info_op;
    info_op.atomo = ERRO;
    info_op.lexema[0] = '\0';
    for (int i = 0; i < n_operadores; i++) {
        int len = strlen(operadores[i]);
        if (strncmp(entrada, operadores[i], len) == 0) {
            info_op.atomo = OPERADOR;
            strncpy(info_op.lexema, entrada, len);
            info_op.lexema[len] = '\0';
            entrada += len;
            info_op.linha = contaLinha;
            return info_op;
        }
    }
    return info_op;
}

TInfoAtomo reconhece_string() {
    TInfoAtomo info_str;
    info_str.atomo = STRING;
    info_str.lexema[0] = '\0';
    entrada++; // consome aspas
    char *ini = entrada;
    while (*entrada && *entrada != '"') entrada++;
    int len = entrada - ini;
    strncpy(info_str.lexema, ini, len);
    info_str.lexema[len] = '\0';
    if (*entrada == '"') entrada++; // consome aspas final
    info_str.linha = contaLinha;
    return info_str;
}

TInfoAtomo reconhece_caractere() {
    TInfoAtomo info_char;
    info_char.atomo = CARACTERE;
    info_char.lexema[0] = '\0';
    entrada++; // consome aspas simples
    char *ini = entrada;
    while (*entrada && *entrada != '\'') entrada++;
    int len = entrada - ini;
    strncpy(info_char.lexema, ini, len);
    info_char.lexema[len] = '\0';
    if (*entrada == '\'') entrada++; // consome aspas final
    info_char.linha = contaLinha;
    return info_char;
}

TInfoAtomo reconhece_comentario() {
    TInfoAtomo info_com;
    info_com.atomo = COMENTARIO;
    info_com.lexema[0] = '\0';
    entrada++; // consome {
    char *ini = entrada;
    while (*entrada && *entrada != '}') {
        if (*entrada == '\n') contaLinha++;
        entrada++;
    }
    int len = entrada - ini;
    strncpy(info_com.lexema, ini, len);
    info_com.lexema[len] = '\0';
    if (*entrada == '}') entrada++; // consome }
    info_com.linha = contaLinha;
    return info_com;
}
