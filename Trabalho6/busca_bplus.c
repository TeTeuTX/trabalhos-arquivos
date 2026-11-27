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
	int folha;
	int n;
	char chaves[MAX_CHAVES][TAM_CEP];
	long ptr[MAX_CHAVES + 1];
};

typedef struct _Cabecalho Cabecalho;

struct _Cabecalho
{
	long raiz;
	long qtd_nos;
	int altura;
};

static FILE *f_arv;
static int nos_lidos = 0;

static void ler_no(long id, No *no)
{
	fseek(f_arv, sizeof(Cabecalho) + id * sizeof(No), SEEK_SET);
	fread(no, sizeof(No), 1, f_arv);
	nos_lidos++;
}

int main(int argc, char** argv)
{
	FILE *f_dados;
	Cabecalho cab;
	No no;
	Endereco e;
	char *inicio, *fim_faixa;
	int i;

	if(argc < 3 || argc > 4 || strlen(argv[2]) != TAM_CEP || (argc == 4 && strlen(argv[3]) != TAM_CEP))
	{
		printf("Uso: %s arquivo_ordenado.dat CEP\n", argv[0]);
		printf("  ou %s arquivo_ordenado.dat CEP_INICIAL CEP_FINAL\n", argv[0]);
		return 1;
	}
	inicio = argv[2];
	fim_faixa = argv[3];

	f_arv = fopen("indice_bplus.dat", "rb");
	if(f_arv == NULL)
	{
		printf("Erro ao abrir indice_bplus.dat. Execute o gera_bplus primeiro.\n");
		return 1;
	}

	f_dados = fopen(argv[1], "rb");
	if(f_dados == NULL)
	{
		printf("Erro ao abrir %s\n", argv[1]);
		fclose(f_arv);
		return 1;
	}

	fread(&cab, sizeof(Cabecalho), 1, f_arv);

	// Desce da raiz ate a folha onde o CEP (ou o inicio da faixa) deveria estar
	ler_no(cab.raiz, &no);
	while(!no.folha)
	{
		i = 0;
		while(i < no.n && strncmp(inicio, no.chaves[i], TAM_CEP) >= 0)
			i++;
		ler_no(no.ptr[i], &no);
	}

	if(argc == 3)
	{
		int achou = 0;
		for(i = 0; i < no.n && !achou; i++)
		{
			if(strncmp(inicio, no.chaves[i], TAM_CEP) == 0)
			{
				fseek(f_dados, no.ptr[i] * sizeof(Endereco), SEEK_SET);
				fread(&e, sizeof(Endereco), 1, f_dados);
				printf("\n--- Endereco Encontrado ---\n");
				printf("Logradouro: %.72s\n", e.logradouro);
				printf("Bairro:     %.72s\n", e.bairro);
				printf("Cidade:     %.72s\n", e.cidade);
				printf("UF:         %.72s\n", e.uf);
				printf("Sigla:      %.2s\n", e.sigla);
				printf("CEP:        %.8s\n", e.cep);
				printf("Posicao no arquivo ordenado: %ld\n", no.ptr[i]);
				achou = 1;
			}
		}
		if(!achou)
			printf("\nCEP %.8s nao encontrado.\n", inicio);
	}
	else
	{
		// Faixa: percorre as folhas encadeadas
		long qtd = 0;
		int fim = 0;
		while(!fim)
		{
			for(i = 0; i < no.n; i++)
			{
				if(strncmp(no.chaves[i], inicio, TAM_CEP) < 0)
					continue;
				if(strncmp(no.chaves[i], fim_faixa, TAM_CEP) > 0)
				{
					fim = 1;
					break;
				}
				fseek(f_dados, no.ptr[i] * sizeof(Endereco), SEEK_SET);
				fread(&e, sizeof(Endereco), 1, f_dados);
				printf("%.8s - %.72s\n", e.cep, e.logradouro);
				qtd++;
			}
			if(!fim)
			{
				if(no.ptr[MAX_CHAVES] == -1)
					fim = 1;
				else
					ler_no(no.ptr[MAX_CHAVES], &no);
			}
		}
		printf("Total na faixa: %ld\n", qtd);
	}

	printf("Nos lidos do indice: %d\n", nos_lidos);

	fclose(f_arv);
	fclose(f_dados);

	return 0;
}