#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define TAILLE_LEX 100
#define TAILLE_TI  200

/* codes des unites lexicales */
#define ID        1
#define NB        2
#define OPREL     3
#define OPADD     4
#define OPMUL     5

#define PROGRAM  10
#define VAR      11
#define INTEGER  12
#define CHAR     13
#define BEGIN    14
#define END      15
#define IF       16
#define THEN     17
#define ELSE     18
#define WHILE    19
#define DO       20
#define READ     21
#define READLN   22
#define WRITE    23
#define WRITELN  24

#define PV       30
#define DP       31
#define VIR      32
#define PT       33
#define AFF      34
#define PO       35
#define PF       36
#define FIN      40

/* attributs */
enum { EGA = 1, DIF, PPQ, PPE, PGQ, PGE };
enum { ADD = 1, SUB, OR };
enum { MULT = 1, DIVI, MOD, AND };

const char *nomUL(int ul){
    switch(ul){
        case ID: return "id";       case NB: return "nb";
        case OPREL: return "oprel"; case OPADD: return "opadd";
        case OPMUL: return "opmul";
        case PROGRAM: return "program"; case VAR: return "var";
        case INTEGER: return "integer"; case CHAR: return "char";
        case BEGIN: return "begin";     case END: return "end";
        case IF: return "if";       case THEN: return "then";
        case ELSE: return "else";   case WHILE: return "while";
        case DO: return "do";       case READ: return "read";
        case READLN: return "readln"; case WRITE: return "write";
        case WRITELN: return "writeln";
        case PV: return "';'";  case DP: return "':'";  case VIR: return "','";
        case PT: return "'.'";  case AFF: return "':='";
        case PO: return "'('";  case PF: return "')'";
        case FIN: return "fin de fichier";
    }
    return "?";
}

FILE *source;
int   ligne = 1;
char  lexeme[TAILLE_LEX];
int   attribut;

/* table des mots cles */
typedef struct { const char *lexeme; int ul; } MotCle;
const MotCle motsCles[] = {
    {"program", PROGRAM}, {"var", VAR}, {"integer", INTEGER}, {"char", CHAR},
    {"begin", BEGIN}, {"end", END}, {"if", IF}, {"then", THEN},
    {"else", ELSE}, {"while", WHILE}, {"do", DO}, {"read", READ},
    {"readln", READLN}, {"write", WRITE}, {"writeln", WRITELN}
};
#define NB_MOTS_CLES (int)(sizeof(motsCles) / sizeof(motsCles[0]))

/* table des identificateurs / table des symboles */
enum { NAT_INCONNUE = 0, NAT_PROGRAMME, NAT_VARIABLE };
enum { TYPE_AUCUN = 0, TYPE_INTEGER, TYPE_CHAR, TYPE_BOOLEEN, TYPE_ERREUR };

typedef struct {
    char lexeme[TAILLE_LEX];
    int  nature;
    int  type;
    int  declare;
    int  ligneDecl;
} Symbole;

Symbole TI[TAILLE_TI];
int nbIdent = 0;

int chercherMotCle(const char *lex){
    for(int i = 0; i < NB_MOTS_CLES; i++)
        if(strcmp(motsCles[i].lexeme, lex) == 0) return motsCles[i].ul;
    return 0;
}

int chercherId(const char *lex){
    for(int i = 0; i < nbIdent; i++)
        if(strcmp(TI[i].lexeme, lex) == 0) return i;
    return -1;
}

/****** Anal Lex ********/

int carSuivant(){
    int c = fgetc(source);
    if(c == '\n') ligne++;
    return c;
}

void reculer(int c){
    if(c == EOF) return;
    if(c == '\n') ligne--;
    ungetc(c, source);
}

int UniLexId(){
    int mc = chercherMotCle(lexeme);
    return mc ? mc : ID;
}

int RangerId(){
    if(chercherMotCle(lexeme)) return 0;
    int pos = chercherId(lexeme);
    if(pos == -1){
        if(nbIdent >= TAILLE_TI){
            fprintf(stderr, "Table des identificateurs pleine\n");
            exit(1);
        }
        strcpy(TI[nbIdent].lexeme, lexeme);
        TI[nbIdent].nature = NAT_INCONNUE;
        TI[nbIdent].type = TYPE_AUCUN;
        TI[nbIdent].declare = 0;
        TI[nbIdent].ligneDecl = 0;
        pos = nbIdent++;
    }
    return pos;
}

void ajouter(char c, char* ch){
    int len = strlen(ch);
    if(len >= TAILLE_LEX - 1){
        fprintf(stderr, "Erreur lexicale ligne %d : lexeme trop long\n", ligne);
        exit(1);
    }
    ch[len] = c;
    ch[len + 1] = '\0';
}

void erreur(int c){
    if(c == EOF)
        fprintf(stderr, "Erreur lexicale ligne %d : fin de fichier inattendue "
                        "(commentaire non ferme ?)\n", ligne);
    else
        fprintf(stderr, "Erreur lexicale ligne %d : caractere '%c' inattendu\n",
                ligne, c);
    exit(1);
}

int analyLex(){
    int etat = 0;
    int car = 0;
    while(1){
        switch(etat){
            case 0:
                lexeme[0] = '\0';
                attribut = 0;
                car = carSuivant();
                if(car == ' ' || car == '\t' || car == '\n' || car == '\r')
                    etat = 0;
                else if(isalpha(car)){ ajouter(car, lexeme); etat = 1; }
                else if(isdigit(car)){ ajouter(car, lexeme); etat = 3; }
                else if(car == '=') etat = 5;
                else if(car == '<') etat = 6;
                else if(car == '>') etat = 10;
                else if(car == '+') etat = 13;
                else if(car == '-') etat = 14;
                else if(car == '|') etat = 15;
                else if(car == '&') etat = 18;
                else if(car == '*') etat = 20;
                else if(car == '/') etat = 21;
                else if(car == '%') etat = 22;
                else if(car == ':') etat = 23;
                else if(car == '(') etat = 26;
                else if(car == ')') etat = 31;
                else if(car == ';') etat = 32;
                else if(car == ',') etat = 33;
                else if(car == '.') etat = 34;
                else if(car == EOF) etat = 35;
                else etat = 17;
                break;

            case 1:
                car = carSuivant();
                if(isalnum(car)) ajouter(car, lexeme);
                else etat = 2;
                break;
            case 2:
                reculer(car);
                attribut = RangerId();
                return UniLexId();

            case 3:
                car = carSuivant();
                if(isdigit(car)) ajouter(car, lexeme);
                else etat = 4;
                break;
            case 4:
                reculer(car);
                attribut = atoi(lexeme);
                return NB;

            case 5:  strcpy(lexeme, "=");  attribut = EGA; return OPREL;
            case 6:
                car = carSuivant();
                if(car == '=') etat = 9;
                else if(car == '>') etat = 8;
                else etat = 7;
                break;
            case 7:  reculer(car); strcpy(lexeme, "<"); attribut = PPQ; return OPREL;
            case 8:  strcpy(lexeme, "<>"); attribut = DIF; return OPREL;
            case 9:  strcpy(lexeme, "<="); attribut = PPE; return OPREL;
            case 10:
                car = carSuivant();
                if(car == '=') etat = 12; else etat = 11;
                break;
            case 11: reculer(car); strcpy(lexeme, ">"); attribut = PGQ; return OPREL;
            case 12: strcpy(lexeme, ">="); attribut = PGE; return OPREL;

            case 13: strcpy(lexeme, "+");  attribut = ADD; return OPADD;
            case 14: strcpy(lexeme, "-");  attribut = SUB; return OPADD;
            case 15:
                car = carSuivant();
                if(car == '|') etat = 16; else etat = 17;
                break;
            case 16: strcpy(lexeme, "||"); attribut = OR;  return OPADD;

            case 17:
                erreur(car);
                break;

            case 18:
                car = carSuivant();
                if(car == '&') etat = 19; else etat = 17;
                break;
            case 19: strcpy(lexeme, "&&"); attribut = AND;  return OPMUL;
            case 20: strcpy(lexeme, "*");  attribut = MULT; return OPMUL;
            case 21: strcpy(lexeme, "/");  attribut = DIVI; return OPMUL;
            case 22: strcpy(lexeme, "%");  attribut = MOD;  return OPMUL;

            case 23:
                car = carSuivant();
                if(car == '=') etat = 25; else etat = 24;
                break;
            case 24: reculer(car); strcpy(lexeme, ":");  return DP;
            case 25: strcpy(lexeme, ":="); return AFF;

            case 26:
                car = carSuivant();
                if(car == '*') etat = 28; else etat = 27;
                break;
            case 27: reculer(car); strcpy(lexeme, "("); return PO;
            case 28:
                car = carSuivant();
                if(car == '*') etat = 29;
                else if(car == EOF) etat = 17;
                else etat = 28;
                break;
            case 29:
                car = carSuivant();
                if(car == ')') etat = 30;
                else if(car == '*') etat = 29;
                else if(car == EOF) etat = 17;
                else etat = 28;
                break;
            case 30:
                etat = 0;
                break;

            case 31: strcpy(lexeme, ")"); return PF;
            case 32: strcpy(lexeme, ";"); return PV;
            case 33: strcpy(lexeme, ","); return VIR;
            case 34: strcpy(lexeme, "."); return PT;
            case 35: strcpy(lexeme, "EOF"); return FIN;
        }
    }
}

/****** Anal Synt + Anal Sem + Generation de code ********/

int symbole;
int nbErreursSem = 0;

void erreurSynt(const char *attendu){
    fprintf(stderr, "Erreur syntaxique ligne %d : %s attendu, trouve '%s'\n",
            ligne, attendu, lexeme);
    exit(1);
}

void erreurSem(const char *msg, const char *nom){
    fprintf(stderr, "Erreur semantique ligne %d : %s '%s'\n", ligne, msg, nom);
    nbErreursSem++;
}

void symbole_suivant(){ symbole = analyLex(); }

void accepter(int ul){
    if(symbole == ul) symbole_suivant();
    else erreurSynt(nomUL(ul));
}

/* code pour la machine a pile */
#define TAILLE_CODE 2000
char code[TAILLE_CODE][TAILLE_LEX + 16];
int nbInstr = 0;
int nbEtiq = 0;

void generer(const char *op, const char *arg){
    if(nbInstr >= TAILLE_CODE){
        fprintf(stderr, "Code trop long\n");
        exit(1);
    }
    if(arg) sprintf(code[nbInstr++], "%s %s", op, arg);
    else    sprintf(code[nbInstr++], "%s", op);
}

int nouvelleEtiq(){ return ++nbEtiq; }

void genererEtiq(const char *op, int e){
    char l[16];
    sprintf(l, "L%d", e);
    generer(op, l);
}

const char *nomType(int t){
    switch(t){
        case TYPE_INTEGER: return "integer";
        case TYPE_CHAR:    return "char";
        case TYPE_BOOLEEN: return "booleen";
    }
    return "?";
}

const char *opOprel(int a){
    const char *n[] = { "", "=", "<>", "<", "<=", ">", ">=" };
    return n[a];
}
const char *opOpadd(int a){
    const char *n[] = { "", "+", "-", "ou" };
    return n[a];
}
const char *opOpmul(int a){
    const char *n[] = { "", "*", "div", "mod", "et" };
    return n[a];
}

int typeVariable(){
    if(TI[attribut].nature != NAT_VARIABLE){
        erreurSem("variable non declaree", lexeme);
        return TYPE_ERREUR;
    }
    return TI[attribut].type;
}

int typeArith(int t1, int t2, const char *op){
    if(t1 == TYPE_ERREUR || t2 == TYPE_ERREUR) return TYPE_ERREUR;
    if(t1 != TYPE_INTEGER || t2 != TYPE_INTEGER){
        erreurSem("operandes entiers attendus pour l'operateur", op);
        return TYPE_ERREUR;
    }
    return TYPE_INTEGER;
}

void verifierCondition(int t){
    if(t != TYPE_BOOLEEN && t != TYPE_INTEGER && t != TYPE_ERREUR)
        erreurSem("condition de type incorrect :", nomType(t));
}

int listeDecl[TAILLE_TI];
int nbListeDecl = 0;

void declarerId(){
    TI[attribut].declare = 1;
    TI[attribut].nature = NAT_VARIABLE;
    TI[attribut].ligneDecl = ligne;
    listeDecl[nbListeDecl++] = attribut;
}

void I();
int Exp_simple();

void Liste_id_prime(){
    if(symbole == VIR){
        symbole_suivant();
        if(symbole != ID) erreurSynt("id");
        declarerId();
        symbole_suivant();
        Liste_id_prime();
    }
}

void Liste_id(){
    if(symbole != ID) erreurSynt("id");
    declarerId();
    symbole_suivant();
    Liste_id_prime();
}

void Type(){
    int t;
    if(symbole == INTEGER) t = TYPE_INTEGER;
    else if(symbole == CHAR) t = TYPE_CHAR;
    else { erreurSynt("integer ou char"); return; }
    for(int i = 0; i < nbListeDecl; i++)
        TI[listeDecl[i]].type = t;
    symbole_suivant();
}

void Dcl(){
    if(symbole == VAR){
        symbole_suivant();
        nbListeDecl = 0;
        Liste_id();
        accepter(DP);
        Type();
        accepter(PV);
        Dcl();
    }
}

int Facteur(){
    int t;
    if(symbole == ID){
        t = typeVariable();
        generer("valeurd", lexeme);
        symbole_suivant();
    }
    else if(symbole == NB){
        t = TYPE_INTEGER;
        generer("empiler", lexeme);
        symbole_suivant();
    }
    else if(symbole == PO){
        symbole_suivant();
        t = Exp_simple();
        accepter(PF);
    }
    else { erreurSynt("id, nb ou '('"); t = TYPE_ERREUR; }
    return t;
}

int Terme_prime(int t1){
    if(symbole == OPMUL){
        const char *op = opOpmul(attribut);
        symbole_suivant();
        int t2 = Facteur();
        generer(op, NULL);
        return Terme_prime(typeArith(t1, t2, op));
    }
    return t1;
}

int Terme(){ return Terme_prime(Facteur()); }

int Exp_simple_prime(int t1){
    if(symbole == OPADD){
        const char *op = opOpadd(attribut);
        symbole_suivant();
        int t2 = Terme();
        generer(op, NULL);
        return Exp_simple_prime(typeArith(t1, t2, op));
    }
    return t1;
}

int Exp_simple(){ return Exp_simple_prime(Terme()); }

int Exp_prime(int t1){
    if(symbole == OPREL){
        const char *op = opOprel(attribut);
        symbole_suivant();
        int t2 = Exp_simple();
        generer(op, NULL);
        if(t1 == TYPE_ERREUR || t2 == TYPE_ERREUR) return TYPE_ERREUR;
        if(t1 != t2){
            erreurSem("comparaison entre types differents avec", op);
            return TYPE_ERREUR;
        }
        return TYPE_BOOLEEN;
    }
    return t1;
}

int Exp(){ return Exp_prime(Exp_simple()); }

void I(){
    int t, te, e1, e2;
    char nom[TAILLE_LEX];
    switch(symbole){
        case ID:
            t = typeVariable();
            strcpy(nom, lexeme);
            generer("valeurg", nom);
            symbole_suivant();
            accepter(AFF);
            te = Exp_simple();
            generer(":=", NULL);
            if(t != TYPE_ERREUR && te != TYPE_ERREUR && t != te){
                char msg[80];
                sprintf(msg, "affectation %s := %s impossible pour", nomType(t), nomType(te));
                erreurSem(msg, nom);
            }
            break;
        case IF:
            symbole_suivant();
            verifierCondition(Exp());
            e1 = nouvelleEtiq();
            e2 = nouvelleEtiq();
            genererEtiq("allersifaux", e1);
            accepter(THEN);
            I();
            genererEtiq("allera", e2);
            genererEtiq("etiq", e1);
            accepter(ELSE);
            I();
            genererEtiq("etiq", e2);
            break;
        case WHILE:
            e1 = nouvelleEtiq();
            e2 = nouvelleEtiq();
            genererEtiq("etiq", e1);
            symbole_suivant();
            verifierCondition(Exp());
            genererEtiq("allersifaux", e2);
            accepter(DO);
            I();
            genererEtiq("allera", e1);
            genererEtiq("etiq", e2);
            break;
        case READ: case READLN:
            symbole_suivant();
            accepter(PO);
            if(symbole != ID) erreurSynt("id");
            t = typeVariable();
            generer("valeurg", lexeme);
            generer("lire", NULL);
            symbole_suivant();
            accepter(PF);
            break;
        case WRITE: case WRITELN:
            symbole_suivant();
            accepter(PO);
            if(symbole != ID) erreurSynt("id");
            t = typeVariable();
            generer("valeurd", lexeme);
            generer("ecrire", NULL);
            symbole_suivant();
            accepter(PF);
            break;
        default:
            erreurSynt("instruction");
    }
}

void Liste_inst_prime(){
    if(symbole == PV){ symbole_suivant(); I(); Liste_inst_prime(); }
}

void Liste_inst(){ I(); Liste_inst_prime(); }

void Inst(){
    if(symbole == ID || symbole == IF || symbole == WHILE || symbole == READ || symbole == READLN
       || symbole == WRITE || symbole == WRITELN)
        Liste_inst();
}

void Inst_composee(){
    accepter(BEGIN);
    Inst();
    accepter(END);
}

void P(){
    accepter(PROGRAM);
    if(symbole != ID) erreurSynt("id (nom du programme)");
    TI[attribut].declare = 1;
    TI[attribut].nature = NAT_PROGRAMME;
    TI[attribut].ligneDecl = ligne;
    symbole_suivant();
    accepter(PV);
    Dcl();
    Inst_composee();
    accepter(PT);
    if(symbole != FIN) erreurSynt("fin de fichier apres '.'");
    generer("halte", NULL);
}

/****** Affichage ********/

void afficherTables(){
    printf("\n=== Table des identificateurs ===\n");
    printf("%-6s %s\n", "Indice", "Lexeme");
    for(int i = 0; i < nbIdent; i++) printf("%-6d %s\n", i, TI[i].lexeme);

    const char *nat[] = { "?", "programme", "variable" };
    printf("\n=== Table des symboles ===\n");
    printf("%-6s %-12s %-10s %-8s %s\n", "Indice", "Lexeme", "Nature", "Type", "Ligne decl.");
    for(int i = 0; i < nbIdent; i++){
        printf("%-6d %-12s %-10s %-8s ", i, TI[i].lexeme, nat[TI[i].nature],
               TI[i].type == TYPE_AUCUN ? "-" : nomType(TI[i].type));
        if(TI[i].declare) printf("%d\n", TI[i].ligneDecl);
        else printf("non declare\n");
    }
}

/****** Main ********/
int main(int argc, char *argv[])
{
    const char *nomFichier = (argc > 1) ? argv[1] : "exemple_code.txt";
    const char *nomCode = "code_pile.txt";
    source = fopen(nomFichier, "r");
    if(source == NULL){
        fprintf(stderr, "Impossible d'ouvrir le fichier '%s'\n", nomFichier);
        return 1;
    }

    printf("=== Unites lexicales ===\n");
    int UL = analyLex();
    while(UL != FIN){
        if(UL <= OPMUL)
            printf("ligne %-3d <%s, %d>\t\"%s\"\n", ligne, nomUL(UL), attribut, lexeme);
        else
            printf("ligne %-3d <%s>\t\"%s\"\n", ligne, nomUL(UL), lexeme);
        UL = analyLex();
    }
    fflush(stdout);

    rewind(source);
    ligne = 1;
    printf("\n=== Analyse syntaxique et semantique ===\n");
    fflush(stdout);
    symbole_suivant();
    P();
    fclose(source);
    printf("Programme syntaxiquement correct.\n");
    fflush(stdout);

    afficherTables();

    if(nbErreursSem > 0){
        printf("\n%d erreur(s) semantique(s) : pas de code genere.\n", nbErreursSem);
        return 1;
    }
    printf("Aucune erreur semantique.\n");

    FILE *f = fopen(nomCode, "w");
    if(f == NULL){
        fprintf(stderr, "Impossible de creer '%s'\n", nomCode);
        return 1;
    }
    printf("\n=== Code pour la machine a pile (%s) ===\n", nomCode);
    for(int i = 0; i < nbInstr; i++){
        fprintf(f, "%s\n", code[i]);
        printf("%3d  %s\n", i, code[i]);
    }
    fclose(f);
    return 0;
}
