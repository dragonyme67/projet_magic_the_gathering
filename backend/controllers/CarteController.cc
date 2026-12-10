#include "CarteController.h"

void CarteController::test(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback
) {
    auto db = drogon::app().getDbClient("default");
    db->execSqlAsync(
        "SELECT nom_imprime, image_png, cout_mana, texte_imprime FROM Cartes "
        "WHERE layout NOT IN ('token', 'double_faced_token', 'emblem') ORDER BY nom_imprime ASC",

        // Requête réussie
        [callback](const drogon::orm::Result& result)
        {
            Json::Value cartes(Json::arrayValue);

            for (const auto& row : result)
            {
                Json::Value carte;
                carte["nom"] = row["nom_imprime"].as<std::string>();
                carte["image"] = row["image_png"].as<std::string>();
                carte["mana"] = row["cout_mana"].as<std::string>();
                carte["description"] = row["texte_imprime"].as<std::string>();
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
 