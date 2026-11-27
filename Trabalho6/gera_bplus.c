//integrantes:
//Ronald Teixeira de Assis
//Rodrigo Americo Nascimento D'icarahy

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CHAVES 64
#define TAM_CEP 8

typedef struct _Endereco Endereco;

struct _Endereco
{
	char logradouro[72];
	char bairro[72];
	char cidade[72];
	char uf[72];
	char sigla[2];
	char cep[8];
	char lixo[2];
};

typedef struct _No No;

struct _No
{
	int folha;                          // 1 = folha, 0 = interno
	int n;                              // quantidade de chaves em uso
	char chaves[MAX_CHAVES][TAM_CEP];
	long ptr[MAX_CHAVES + 1];           // interno: filhos | folha: posicao do registro (ptr[MAX_CHAVES] = proxima folha)
};

typedef struct _Cabecalho Cabecalho;

struct _Cabecalho
{
	long raiz;
	long qtd_nos;
	int altura;
};

// Guarda, para cada no de um nivel, a menor chave da sua subarvore e o seu id
typedef struct _Filho Filho;

struct _Filho
{
	char chave[TAM_CEP];
	long id;
};

static FILE *f_arv;
static Cabecalho cab;

// Le o proximo registro com CEP diferente do anterior (padrao da quebra de controle).
// Devolve 1 e a posicao do registro em *pos, ou 0 se o arquivo acabou.
static int le_unico(FILE *f, Endereco *e, long *proximo, long *pos, char *ant, int *tem_ant)
{
	while(fread(e, sizeof(Endereco), 1, f) == 1)
	{
		*pos = (*proximo)++;
		if(!*tem_ant || strncmp(e->cep, ant, TAM_CEP) != 0)
		{
			memcpy(ant, e->cep, TAM_CEP);
			*tem_ant = 1;
			return 1;
		}
	}
	return 0;
}

static long novo_no(No *no)
{
	long id = cab.qtd_nos++;
	fseek(f_arv, sizeof(Cabecalho) + id * sizeof(No), SEEK_SET);
	fwrite(no, sizeof(No), 1, f_arv);
	return id;
}

int main(int argc, char** argv)
{
	FILE *f_dados;
	Endereco e;
	No no;
	Filho *nivel, *novo;
	char ant[TAM_CEP];
	int tem_ant, i, j, cap;
	long proximo, pos, unicos, nfolhas, qtd, nnos, base, extra, k, nf;

	if(argc < 2)
	{
		printf("Uso: %s arquivo_ordenado.dat\n", argv[0]);
		return 1;
	}

	f_dados = fopen(argv[1], "rb");
	if(f_dados == NULL)
	{
		printf("Erro ao abrir %s\n", argv[1]);
		return 1;
	}

	f_arv = fopen("indice_bplus.dat", "wb");
	if(f_arv == NULL)
	{
		printf("Erro ao criar indice_bplus.dat\n");
		fclose(f_dados);
		return 1;
	}

	// Passada 1: conta os CEPs distintos para distribuir igualmente entre as folhas
	unicos = 0;
	proximo = 0;
	tem_ant = 0;
	while(le_unico(f_dados, &e, &proximo, &pos, ant, &tem_ant))
		unicos++;
	rewind(f_dados);

	cab.raiz = 0;
	cab.qtd_nos = 0;
	cab.altura = 1;
	fwrite(&cab, sizeof(Cabecalho), 1, f_arv);

	// Arquivo vazio: raiz e uma folha vazia
	if(unicos == 0)
	{
		memset(&no, 0, sizeof(No));
		no.folha = 1;
		no.ptr[MAX_CHAVES] = -1;
		cab.raiz = novo_no(&no);
		goto fim;
	}

	// Passada 2: monta as folhas na ordem em que os registros aparecem
	nfolhas = (unicos + MAX_CHAVES - 1) / MAX_CHAVES;
	base = unicos / nfolhas;
	extra = unicos % nfolhas;
	nivel = (Filho*) malloc(nfolhas * sizeof(Filho));

	proximo = 0;
	tem_ant = 0;
	for(i = 0; i < nfolhas; i++)
	{
		cap = base + (i < extra);
		memset(&no, 0, sizeof(No));
		no.folha = 1;

		for(j = 0; j < cap; j++)
		{
			le_unico(f_dados, &e, &proximo, &pos, ant, &tem_ant);
			memcpy(no.chaves[j], e.cep, TAM_CEP);
			no.ptr[j] = pos;
		}
		no.n = cap;
		no.ptr[MAX_CHAVES] = (i == nfolhas - 1) ? -1 : cab.qtd_nos + 1;

		nivel[i].id = novo_no(&no);
		memcpy(nivel[i].chave, no.chaves[0], TAM_CEP);
	}
	fclose(f_dados);

	// Niveis internos: agrupa os nos do nivel de baixo ate sobrar so a raiz
	qtd = nfolhas;
	while(qtd > 1)
	{
		nnos = (qtd + MAX_CHAVES) / (MAX_CHAVES + 1);
		base = qtd / nnos;
		extra = qtd % nnos;
		novo = (Filho*) malloc(nnos * sizeof(Filho));

		k = 0;
		for(i = 0; i < nnos; i++)
		{
			nf = base + (i < extra);
			memset(&no, 0, sizeof(No));
			no.folha = 0;
			no.n = nf - 1;

			for(j = 0; j < nf; j++)
			{
				no.ptr[j] = nivel[k + j].id;
				if(j > 0)
					memcpy(no.chaves[j - 1], nivel[k + j].chave, TAM_CEP);
			}

			novo[i].id = novo_no(&no);
			memcpy(novo[i].chave, nivel[k].chave, TAM_CEP);
			k += nf;
		}

		free(nivel);
		nivel = novo;
		qtd = nnos;
		cab.altura++;
	}

	cab.raiz = nivel[0].id;
	free(nivel);

fim:
	fseek(f_arv, 0, SEEK_SET);
	fwrite(&cab, sizeof(Cabecalho), 1, f_arv);
	fclose(f_arv);

	printf("CEPs distintos indexados: %ld\n", unicos);
	printf("Nos na arvore: %ld\n", cab.qtd_nos);
	printf("Altura da arvore: %d\n", cab.altura);
	printf("Indice B+ salvo em indice_bplus.dat\n");

	return 0;
}