#include "CarteController.h"

#include <sstream>

// colonne JSON (couleurs : ["W","U"]) ; tableau vide si elle est invalide
static Json::Value tableauJson(const std::string& texte) {
    Json::Value valeur;
    std::istringstream flux(texte);
    if (!Json::parseFromStream(Json::CharReaderBuilder(), flux, &valeur, nullptr) || !valeur.isArray())
        return Json::Value(Json::arrayValue);
    return valeur;
}

// Une carte par impression française, avec son impression anglaise (même set, même numéro) pour l'affichage en anglais
void CarteController::test(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    auto db = drogon::app().getDbClient("default");
    db->execSqlAsync(
        "SELECT fr.id, fr.nom, fr.nom_imprime, fr.image_png, en.image_png AS image_en, "
        "fr.texte_oracle, fr.texte_imprime, fr.ligne_type, fr.ligne_type_imprimee, "
        "fr.cout_mana, fr.cmc, fr.couleurs, fr.code_set, fr.nom_set, fr.numero_collection "
        "FROM Cartes fr "
        "LEFT JOIN Cartes en ON en.code_set = fr.code_set AND en.numero_collection = fr.numero_collection AND en.langue = 'en' "
        "WHERE fr.langue = 'fr' AND fr.layout NOT IN ('token', 'double_faced_token', 'emblem') "
        "ORDER BY fr.nom_imprime ASC",

        // Requête réussie
        [callback](const drogon::orm::Result& result)
        {
            Json::Value cartes(Json::arrayValue);

            for (const auto& row : result)
            {
                Json::Value carte;
                carte["id"] = row["id"].as<std::string>();
                carte["nomFr"] = row["nom_imprime"].as<std::string>();
                carte["nomEn"] = row["nom"].as<std::string>();
                carte["imageFr"] = row["image_png"].as<std::string>();
                carte["imageEn"] = row["image_en"].isNull() ? carte["imageFr"].asString() : row["image_en"].as<std::string>();
                carte["descriptionFr"] = row["texte_imprime"].as<std::string>();
                carte["descriptionEn"] = row["texte_oracle"].as<std::string>();
                carte["typeFr"] = row["ligne_type_imprimee"].as<std::string>();
                carte["typeEn"] = row["ligne_type"].as<std::string>();
                carte["mana"] = row["cout_mana"].as<std::string>();
                carte["cmc"] = row["cmc"].as<double>();
                carte["couleurs"] = tableauJson(row["couleurs"].as<std::string>());
                carte["codeSet"] = row["code_set"].as<std::string>();
                carte["nomSet"] = row["nom_set"].as<std::string>();
                carte["numero"] = row["numero_collection"].as<std::string>();
                cartes.append(carte);
            }

            auto response =
                drogon::HttpResponse::newHttpJsonResponse(cartes);

            callback(response);
        },

        // Erreur SQL ou connexion
        [callback](const drogon::orm::DrogonDbException& e)
        {
            Json::Value erreur;
            erreur["error"] = e.base().what();

            auto response =
                drogon::HttpResponse::newHttpJsonResponse(erreur);

            response->setStatusCode(
                drogon::k500InternalServerError
            );

            callback(response);
        }
    );
}
